#include "mysql_priv.h"
#include <tcutil.h>
#include <tcbdb.h>

typedef struct st_tocab_share {
  const char *name;
  THR_LOCK lock;
  uint use_count;
  struct st_tocab_share *next;
  TCBDB *dbh;
} TOCAB_SHARE;

class ha_tocab: public handler
{
private:
  THR_LOCK_DATA lock;
  TOCAB_SHARE *share;
  BDBCUR *dbcur;
  String row_buf;
  int last_key;
  bool first_row;
  bool keyread;
  uchar *key_buffer;
  void unpack_row(const uchar *from, uchar *to);
  bool pack_row(const uchar *from);
  int pack_key(uchar *key,int key_num, const uchar *record);
  int get_cursor_row(int key, uchar *buf);
public:
  ha_tocab(handlerton *hton, TABLE_SHARE *table_arg)
    : handler(hton, table_arg), key_buffer(0) { }
  const char *table_type() const;
  const char **bas_ext() const;
  ulonglong table_flags() const;
  int create(const char *name, TABLE *table_arg,
             HA_CREATE_INFO *create_info);
  THR_LOCK_DATA **store_lock(THD *thd, THR_LOCK_DATA **to,
                             enum thr_lock_type lock_type);
  int open(const char *name, int mode, uint test_if_locked);
  int close(void);
  int rnd_init(bool scan);
  int rnd_next(uchar *buf);
  void position(const uchar *record);
  int rnd_pos(uchar *buf, uchar *pos);
  int info(uint flag);
  int write_row(uchar *buf);
  bool get_error_message(int error, String *buf);
  int extra(enum ha_extra_function hint);
  const char *index_type(uint key_number);
  ulong index_flags(uint inx, uint part, bool all_parts) const;
  int index_read(uchar *buf, const uchar *key, uint key_len,
                         enum ha_rkey_function find_flag);
  int index_read_last(uchar *buf, const uchar *key, uint key_len);
  int index_next(uchar *buf);
  int index_prev(uchar *buf);
  int index_first(uchar *buf);
  int index_last(uchar *buf);
  ha_rows records_in_range(uint inx, key_range *min_key, key_range *max_key);
  uint max_supported_keys() const;
  int delete_all_rows();
};
