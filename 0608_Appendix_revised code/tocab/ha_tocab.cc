#include "ha_tocab.h"

static int tocab_compare(const char *aptr, int asiz,
                         const char *bptr, int bsiz,
                         void *op);
static int tc_error(TCBDB *dbh);

static handler* tocab_create_handler(handlerton *hton,
                    TABLE_SHARE *table, MEM_ROOT *mem_root)
{
  return new (mem_root) ha_tocab(hton, table);
}

struct ha_table_option_struct
{
  ulonglong lmemb, nmemb, bnum, apow, fpow;
  bool large;
  uint compression;
};

ha_create_table_option table_option_list[]=
{
  HA_TOPTION_NUMBER("lmemb", lmemb,  128, 1, 65535, 1),
  HA_TOPTION_NUMBER("nmemb", nmemb,  256, 1, 65535, 1),
  HA_TOPTION_NUMBER("bnum",  bnum, 16381, 1, 65535, 1),
  HA_TOPTION_NUMBER("apow",  apow,     8, 0, 256, 1),
  HA_TOPTION_NUMBER("fpow",  fpow,    10, 0, 256, 1),
  HA_TOPTION_BOOL("large",   large, false),
  HA_TOPTION_ENUM("compression", compression, "none,deflate,bzip2,tcbs", 0),
  HA_TOPTION_END
};

static int tocab_init(void *p)
{
  handlerton *tocab_hton = (handlerton *)p;
  tocab_hton->create = tocab_create_handler;
  tocab_hton->table_options= table_option_list;
  return 0;
}

struct st_mysql_storage_engine tocab_storage_engine =
{ MYSQL_HANDLERTON_INTERFACE_VERSION };

mysql_declare_plugin(tocab)
{
  MYSQL_STORAGE_ENGINE_PLUGIN,
  &tocab_storage_engine,
  "TOCAB",
  "Sergei Golubchik",
  "An example storage engine that uses Tokyo Cabinet library",
  PLUGIN_LICENSE_GPL,
  tocab_init,
  NULL,
  0x0001,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

static TOCAB_SHARE *find_or_create_share(
                       const char *table_name, TABLE *table)
{
  TOCAB_SHARE *share;
  for (share = (TOCAB_SHARE*)table->s->ha_data;
       share; share = share->next)
    if (my_strcasecmp(table_alias_charset,
                      table_name, share->name) == 0)
      return share;
  share = (TOCAB_SHARE*)alloc_root(&table->s->mem_root,
                                   sizeof(*share));
  bzero(share, sizeof(*share));
  share->name = strdup_root(&table->s->mem_root, table_name);
  share->next = (TOCAB_SHARE*)table->s->ha_data;
  table->s->ha_data = share;
  return share;
}

THR_LOCK_DATA **ha_tocab::store_lock(THD *thd,
          THR_LOCK_DATA **to, enum thr_lock_type lock_type)
{
  if (lock_type != TL_IGNORE && lock.type == TL_UNLOCK)
    lock.type = lock_type;
  *to ++= &lock;
  return to;
}

const char *ha_tocab::table_type() const { return "TOCAB"; }

const char **ha_tocab::bas_ext() const {
  static const char *exts[] = { ".tocab", 0 };
  return exts;
}

const char *ha_tocab::index_type(uint key_number)
{
  return "BTREE";
}

uint ha_tocab::max_supported_keys() const { return 128; }

ulong ha_tocab::index_flags(uint inx, uint part,
                            bool all_parts) const
{
  return HA_READ_NEXT | HA_READ_PREV | HA_READ_ORDER |
    HA_READ_RANGE | (inx ? HA_KEYREAD_ONLY : 0);
}

ulonglong ha_tocab::table_flags() const
{
  return HA_NO_TRANSACTIONS |
        HA_TABLE_SCAN_ON_INDEX |
        HA_REC_NOT_IN_SEQ |
        HA_NULL_IN_KEY |
        HA_STATS_RECORDS_IS_EXACT |
        HA_CAN_INDEX_BLOBS |
        HA_AUTO_PART_KEY |
        HA_PRIMARY_KEY_IN_READ_INDEX |
        HA_REQUIRE_PRIMARY_KEY ;
}

static TCBDB *open_tcdb(const char *name, TABLE *table,
                        int *error)
{
  char fname[FN_REFLEN+10];
  strcpy(fname, name);
  strcat(fname, ".tocab");
  *error = 0;
  TCBDB *dbh = tcbdbnew();
  if (!dbh) {
    *error = HA_ERR_OUT_OF_MEM;
    return 0;
  }
  ha_table_option_struct *opts=
    (ha_table_option_struct*)table->s->option_struct;
  if (tcbdbsetmutex(dbh) &&
      tcbdbtune(dbh, opts->lmemb, opts->nmemb, opts->bnum,
                opts->apow, opts->fpow,
                (opts->large ? BDBTLARGE : 0) |
                (opts->compression == 1 ? BDBTDEFLATE : 0) |
                (opts->compression == 2 ? BDBTBZIP : 0) |
                (opts->compression == 3 ? BDBTTCBS : 0)) &&
      tcbdbsetcmpfunc(dbh, tocab_compare, table->s) &&
      tcbdbopen(dbh, fname, BDBOWRITER|BDBOCREAT))
    return dbh;
  *error = tc_error(dbh);
  tcbdbdel(dbh);
  return 0;
}

int ha_tocab::create(const char *name, TABLE *table_arg,
                    HA_CREATE_INFO *create_info)
{
  int err;
  TCBDB *dbh = open_tcdb(name, table_arg, &err);
  if (dbh) {
    tcbdbclose(dbh);
    tcbdbdel(dbh);
  }
  return err;
}

int ha_tocab::open(const char *name, int mode,
                   uint test_if_locked)
{
  int err;
  ref_length = table->key_info[0].key_length + 1;
  int max_key_len = 0;
  for (int i = 1; i < table->s->keys; i++)
    if (max_key_len < table->key_info[i].key_length)
      max_key_len = table->key_info[i].key_length;
  key_buffer = (uchar*)malloc(max_key_len + 1 + ref_length);
  if (key_buffer == 0)
    return HA_ERR_OUT_OF_MEM;

  share = find_or_create_share(name, table);
  if (share->use_count == 0) {
    share->dbh = open_tcdb(name, table, &err);
    if (err) {
      free(key_buffer);
      key_buffer = 0;
      return err;
    }
    thr_lock_init(&share->lock);
  }
  share->use_count++;

  thr_lock_data_init(&share->lock,&lock,NULL);
  dbcur = tcbdbcurnew(share->dbh);
  if (!dbcur) {
    close();
    return HA_ERR_OUT_OF_MEM;
  }
  keyread = false;
  return 0;
}

int ha_tocab::close(void)
{
  free(key_buffer);
  key_buffer = 0;
  tcbdbcurdel(dbcur);
  dbcur = 0;
  if (--share->use_count == 0) {
    thr_lock_delete(&share->lock);
    tcbdbclose(share->dbh);
    tcbdbdel(share->dbh);
  }
  return 0;
}

int ha_tocab::index_read(uchar *buf, const uchar *key,
               uint key_len, enum ha_rkey_function find_flag)
{
  int reclen;
  const void *rec;
  table->status = STATUS_NOT_FOUND;

  key_buffer[0] = active_index;
  memcpy(key_buffer+1, key, key_len);
  key_len++;

  switch (find_flag) {
  case HA_READ_KEY_OR_NEXT:
    if (!tcbdbcurjump(dbcur, key_buffer, key_len))
      return tc_error(share->dbh);
    break;
  case HA_READ_PREFIX_LAST_OR_PREV:
    key_buffer[0] |= 0x80;
    if (!tcbdbcurjumpback(dbcur, key_buffer, key_len))
      return tc_error(share->dbh);
    break;
  case HA_READ_KEY_EXACT:
    if (!tcbdbcurjump(dbcur, key_buffer, key_len))
      return tc_error(share->dbh);
    rec = tcbdbcurkey3(dbcur, &reclen);
    if (tocab_compare((char*)rec, key_len,
               (char*)key_buffer, key_len, table->s))
      return HA_ERR_KEY_NOT_FOUND;
    break;
  case HA_READ_AFTER_KEY:
    key_buffer[0] |= 0x80;
    if (!tcbdbcurjumpback(dbcur, key_buffer, key_len)) {
      if (!tcbdbcurjump(dbcur, key_buffer, key_len))
        return HA_ERR_KEY_NOT_FOUND;
    }
    else
    if (!tcbdbcurnext(dbcur))
      return HA_ERR_KEY_NOT_FOUND;
    break;
  case HA_READ_BEFORE_KEY:
    if (!tcbdbcurjump(dbcur, key_buffer, key_len)) {
      if (!tcbdbcurjumpback(dbcur, key_buffer, key_len))
        return HA_ERR_KEY_NOT_FOUND;
    }
    else
      if (!tcbdbcurprev(dbcur))
        return HA_ERR_KEY_NOT_FOUND;
    break;
  case HA_READ_PREFIX_LAST:
    key_buffer[0] |= 0x80;
    if (!tcbdbcurjumpback(dbcur, key_buffer, key_len))
      return tc_error(share->dbh);
    rec = tcbdbcurkey3(dbcur, &reclen);
    if (tocab_compare((char*)rec, key_len,
               (char*)key_buffer, key_len, table->s))
      return HA_ERR_KEY_NOT_FOUND;
    break;
  default: return HA_ERR_WRONG_COMMAND;
  }

  return get_cursor_row(active_index, buf);
}

int ha_tocab::index_first(uchar *buf)
{
  return index_read(buf, 0, 0, HA_READ_KEY_OR_NEXT);
}

int ha_tocab::index_last(uchar *buf)
{
  return index_read(buf, 0, 0, HA_READ_PREFIX_LAST);
}

int ha_tocab::index_read_last(uchar *buf,
                            const uchar *key, uint key_len)
{
  return index_read(buf, key, key_len, HA_READ_PREFIX_LAST);
}

int ha_tocab::index_next(uchar *buf)
{
  table->status = STATUS_NOT_FOUND;
  if (!tcbdbcurnext(dbcur))
    return HA_ERR_END_OF_FILE;
  return get_cursor_row(active_index, buf);
}

int ha_tocab::index_prev(uchar *buf)
{
  table->status = STATUS_NOT_FOUND;
  if (!tcbdbcurprev(dbcur))
    return HA_ERR_END_OF_FILE;
  return get_cursor_row(active_index, buf);
}

bool ha_tocab::pack_row(const uchar *from)
{
  uint max_length = table->s->reclength;
  for (int i = 0; i < table->s->blob_fields ; i++) {
    Field_blob *blob = (Field_blob*)
                  table->field[table->s->blob_field[i]];
    max_length += blob->get_packed_size(from +
                            blob->offset(table->record[0]),
                                table->s->db_low_byte_first);
  }
  if (row_buf.realloc(max_length))
    return 1;

  uchar *to = (uchar*)row_buf.ptr();
  memcpy(to, from, table->s->null_bytes);
  to += table->s->null_bytes;
  for (Field **field = table->field ; *field ; field++)
    if (!((*field)->is_null()))
      to = (*field)->pack(to,
                from + (*field)->offset(table->record[0]));

  row_buf.length(to - (uchar*)row_buf.ptr());
  return 0;
}


void ha_tocab::unpack_row(const uchar *from, uchar *to)
{
  memcpy(to, from, table->s->null_bytes);
  from += table->s->null_bytes;
  for (Field **field = table->field ; *field ; field++)
    if (!((*field)->is_null()))
      from = (*field)->unpack(to +
                (*field)->offset(table->record[0]), from);
}

void key_copy(uchar *to_key, uchar *from_record,
              KEY *key_info, uint key_length);
void key_restore(uchar *to_record, uchar *from_key,
              KEY *key_info, uint key_length);

int ha_tocab::pack_key(uchar *key, int key_num,
                       const uchar *record)
{
  *key++ = key_num;
  key_copy(key, const_cast<uchar*>(record),
           &table->key_info[key_num], 0);
  if (key_num == 0)
    return ref_length;

  key+= table->key_info[key_num].key_length;
  *key++ = 0;
  key_copy(key, const_cast<uchar*>(record),
           &table->key_info[0], 0);
  return table->key_info[key_num].key_length + 1 + ref_length;
}

int ha_tocab::get_cursor_row(int key, uchar *buf)
{
  int reclen;
  const void *rec;
  rec = tcbdbcurkey3(dbcur, &reclen);
  if (*(uchar*)rec != key)
    return HA_ERR_END_OF_FILE;
  table->status = 0;

  if (key == 0) {
    rec = tcbdbcurval3(dbcur, &reclen);
    unpack_row((uchar*)rec, buf);
    return 0;
  }

  int klen = table->key_info[key].key_length;
  if (keyread) {
    key_restore(buf, (uchar*)rec + 1,
                &table->key_info[key], klen);
    key_restore(buf, (uchar*)rec + klen + 2,
                &table->key_info[0], ref_length - 1);
    return 0;
  }

  return rnd_pos(buf, (uchar*)rec + klen + 1);
}

static int tocab_compare(const char *aptr, int asiz,
                         const char *bptr, int bsiz,
                         void *op)
{
  TABLE_SHARE *table = (TABLE_SHARE*)op;
  int prefix_retval = -1;
  if (*aptr & 0x80 || *bptr & 0x80)
    prefix_retval = 1;

  int keynum = *aptr & 0x7F;
  int keynumb = *bptr & 0x7F;
  if (keynum != keynumb)
    return keynum - keynumb;

  int null_found = 0;
  const char *aend = aptr+asiz;
  const char *bend = bptr+bsiz;

  for (;;) {
    aptr++;
    bptr++;
    KEY *key_info = &table->key_info[keynum];
    for (int i = 0; i < key_info->key_parts; i++) {
      if (aptr >= aend)
        return bptr >= bend ? 0 : prefix_retval;
      if (bptr >= bend)
        return -prefix_retval;

      KEY_PART_INFO *key_part = & key_info->key_part[i];
      int off = 0;
      if (key_part->null_bit) {
        if (*aptr != *bptr) return *bptr - *aptr;
        null_found |= *aptr;
        off = 1;
      }
      int cmp = key_part->field->key_cmp((uchar*)aptr + off,
                                         (uchar*)bptr + off);
      if (cmp) return cmp;
      aptr += key_part->store_length;
      bptr += key_part->store_length;
    }
    if ((key_info->flags & HA_NOSAME) && !null_found)
      return 0;
    keynum = 0;
  }
  return 0;
}


int ha_tocab::rnd_init(bool scan)
{
  first_row = true;
  active_index = 0;
  return 0;
}

int ha_tocab::rnd_next(uchar *buf)
{
  if (first_row) {
    first_row = false;
    return index_first(buf);
  }
  else
    return index_next(buf);
}


void ha_tocab::position(const uchar *record)
{
  pack_key(ref, 0, record);
}

int ha_tocab::rnd_pos(uchar *buf, uchar *pos)
{
  int reclen;
  const void *rec = tcbdbget3(share->dbh, pos,
                              ref_length, &reclen);
  table->status = 0;
  unpack_row((uchar*)rec, buf);
  return 0;
}


int ha_tocab::write_row(uchar *buf)
{
  if (table->timestamp_field_type &
      TIMESTAMP_AUTO_SET_ON_INSERT)
    table->timestamp_field->set_time();
  if (table->next_number_field && buf == table->record[0]) {
    int error;
    if ((error= update_auto_increment()))
      return error;
  }

  if (pack_row(buf))
    return HA_ERR_OUT_OF_MEM;
  int key_len = pack_key(ref, 0, buf);

  tcbdbtranbegin(share->dbh);
  last_key = 0;
  if (!tcbdbputkeep(share->dbh, ref, key_len,
                    row_buf.ptr(), row_buf.length()))
    goto error;

  for (int idx=1; idx < table->s->keys; idx++) {
    int key_len = pack_key(key_buffer, last_key = idx, buf);
    if (!tcbdbputkeep(share->dbh, key_buffer, key_len, "", 0))
      goto error;
  }

  tcbdbtrancommit(share->dbh);
  return 0;

error:
  int err=tc_error(share->dbh);
  tcbdbtranabort(share->dbh);
  return err;
}

int ha_tocab::delete_all_rows()
{
  if (tcbdbvanish(share->dbh))
    return 0;
  return tc_error(share->dbh);
}

int ha_tocab::extra(enum ha_extra_function hint)
{
  if (hint == HA_EXTRA_KEYREAD)
    keyread=true;
  if (hint == HA_EXTRA_NO_KEYREAD)
    keyread=false;
  return 0;
}

int ha_tocab::info(uint flag)
{
  if (flag & HA_STATUS_VARIABLE)
    stats.records = tcbdbrnum(share->dbh) / table->s->keys;
  if (flag & HA_STATUS_ERRKEY)
    errkey = last_key;
  return 0;
}

ha_rows ha_tocab::records_in_range(uint inx,
                                   key_range *min_key,
                                   key_range *max_key)
{
  return 10;
}

static int tc_error(TCBDB *dbh)
{
  int err;
  switch(err = tcbdbecode(dbh)) {
  case TCESUCCESS: return 0;
  case TCEKEEP:    return HA_ERR_FOUND_DUPP_KEY;
  case TCENOREC:   return HA_ERR_KEY_NOT_FOUND;
  case TCENOFILE:  return HA_ERR_NO_SUCH_TABLE;
  case TCENOPERM:  return HA_ERR_TABLE_READONLY;
  case TCEMETA:    return HA_ERR_NOT_A_TABLE;
  case TCERHEAD:   return HA_ERR_CRASHED;
  default:         return err+10000;
  }
}

bool ha_tocab::get_error_message(int error, String *buf)
{
  const char *msg=tcbdberrmsg(error-10000);
  buf->set(msg, strlen(msg), &my_charset_bin);
  return false;
}

