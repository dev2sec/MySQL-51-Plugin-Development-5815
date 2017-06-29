#include <mysql_priv.h>

static char *static_text_varchar;
static ulong static_text_rows;

static MYSQL_SYSVAR_STR(text, static_text_varchar, PLUGIN_VAR_MEMALLOC,
  "The value of VARCHAR columns in the static engine tables",
  NULL, NULL, "Hello World!");

static MYSQL_SYSVAR_ULONG(rows, static_text_rows, 0,
  "Number of rows in the static engine tables",
  NULL, NULL, 3, 0, 0, 0);

static struct st_mysql_sys_var* static_text_sys_var[] = {
  MYSQL_SYSVAR(text),
  MYSQL_SYSVAR(rows),
  NULL
};

typedef struct st_static_text {
  const char *name;
  THR_LOCK lock;
  uint use_count;
  struct st_static_text *next;
} STATIC_SHARE;

class ha_static_text: public handler
{
private:
  THR_LOCK_DATA lock;
  STATIC_SHARE *share;
  ulong returned_data;

public:
  ha_static_text(handlerton *hton, TABLE_SHARE *table_arg)
    : handler(hton, table_arg) { }
  const char *table_type() const { return "STATIC_TEXT"; }
  const char **bas_ext() const {
    static const char *exts[] = { 0 };
    return exts; 
  }
  ulonglong table_flags() const;
  ulong index_flags(uint inx, uint part, bool all_parts) const
  { return 0; }
  int create(const char *name, TABLE *table_arg,
             HA_CREATE_INFO *create_info) { return 0; }
  THR_LOCK_DATA **store_lock(THD *thd, THR_LOCK_DATA **to,
                             enum thr_lock_type lock_type);
  int open(const char *name, int mode, uint test_if_locked);
  int close(void);
  int rnd_init(bool scan);
  int rnd_next(unsigned char *buf);
  void position(const uchar *record);
  int rnd_pos(uchar * buf, uchar *pos);
  int info(uint flag);
};

static STATIC_SHARE *find_or_create_share(
                       const char *table_name, TABLE *table)
{
  STATIC_SHARE *share;
  for (share = (STATIC_SHARE*)table->s->ha_data;
       share; share = share->next)

    if (my_strcasecmp(table_alias_charset,
                      table_name, share->name) == 0)
      return share;
  share = (STATIC_SHARE*)alloc_root(&table->s->mem_root, sizeof(*share));
  bzero(share, sizeof(*share));
  share->name = strdup_root(&table->s->mem_root, table_name);
  share->next = (STATIC_SHARE*)table->s->ha_data;
  table->s->ha_data = share;
  return share;
}

int ha_static_text::open(const char *name, int mode,
                         uint test_if_locked)
{
  share = find_or_create_share(name, table);
  if (share->use_count++ == 0)
    thr_lock_init(&share->lock);
  thr_lock_data_init(&share->lock,&lock,NULL);

  return 0;
}

int ha_static_text::close(void)
{
  if (--share->use_count == 0)
    thr_lock_delete(&share->lock);
  return 0;
}

ulonglong ha_static_text::table_flags() const
{
  return HA_NO_TRANSACTIONS | HA_STATS_RECORDS_IS_EXACT |
         HA_REC_NOT_IN_SEQ;
}

THR_LOCK_DATA **ha_static_text::store_lock(THD *thd,
          THR_LOCK_DATA **to, enum thr_lock_type lock_type)
{
  if (lock_type != TL_IGNORE && lock.type == TL_UNLOCK)
    lock.type = lock_type;
  *to ++= &lock;
  return to;
}

static void fill_record(TABLE *table, unsigned char *buf,
                        ulong row_num)
{
  my_bitmap_map *old_map = dbug_tmp_use_all_columns(table, table->write_set);
  
  my_ptrdiff_t offset = (my_ptrdiff_t) (buf - table->record[0]);
  for (uint i = 0; i < table->s->fields; i++)
  {
    Field *field = table->field[i];
    field->move_field_offset(offset);
    field->set_notnull();  
    if (field->type() == MYSQL_TYPE_VARCHAR)
      field->store(static_text_varchar,
                   strlen(static_text_varchar),
                   system_charset_info);
    else if (field->type() == MYSQL_TYPE_LONG)
      field->store(row_num, false);
    field->move_field_offset(-offset);
  }
  dbug_tmp_restore_column_map(table->write_set, old_map);
}

int ha_static_text::rnd_init(bool scan)
{
  returned_data = 0;
  return 0;
}

int ha_static_text::rnd_next(unsigned char *buf)
{
  if (returned_data >= static_text_rows)
    return HA_ERR_END_OF_FILE;

  fill_record(table, buf, ++returned_data);
  return 0;
}

void ha_static_text::position(const uchar *record)
{
  *(ulong*)ref = returned_data;
}

int ha_static_text::rnd_pos(uchar * buf, uchar *pos)
{
  ulong row_num;
  memcpy(&row_num, pos, sizeof(row_num));
  fill_record(table, buf, row_num);
  return 0;
}

int ha_static_text::info(uint flag)
{
  if (flag & HA_STATUS_VARIABLE)
    stats.records = static_text_rows;
  return 0;
}

static handler* static_text_create_handler(handlerton *hton,
                     TABLE_SHARE *table, MEM_ROOT *mem_root)
{
  return new (mem_root) ha_static_text(hton, table);
}

static int static_text_init(void *p)
{
  handlerton *static_text_hton = (handlerton *)p;
  static_text_hton->create = static_text_create_handler;
  return 0;
}

struct st_mysql_storage_engine static_text_storage_engine =
{ MYSQL_HANDLERTON_INTERFACE_VERSION };

mysql_declare_plugin(static_text)
{
  MYSQL_STORAGE_ENGINE_PLUGIN,
  &static_text_storage_engine,
  "STATIC_TEXT",
  "Andrew Hutchings (Andrew.Hutchings@Sun.COM)",
  "An example static text storage engine",
  PLUGIN_LICENSE_GPL,
  static_text_init,
  NULL,
  0x0001,
  NULL,
  static_text_sys_var,
  NULL
}
mysql_declare_plugin_end;

