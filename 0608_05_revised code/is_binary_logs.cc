#define MYSQL_SERVER
#include <mysql_priv.h>

bool schema_table_store_record(THD *thd, TABLE *table);

ST_FIELD_INFO binary_logs_fields[] =
{
  {"LOG_NAME", 255, MYSQL_TYPE_STRING, 0, 0, 0, 0},
  {"FILE_SIZE", 20, MYSQL_TYPE_LONGLONG, 0, 0, 0, 0},
  {0, 0, MYSQL_TYPE_NULL, 0, 0, 0, 0}
};

int fill_binary_logs(THD *thd, TABLE_LIST *tables, COND *cond)
{
  TABLE *table = tables->table;
  IO_CACHE *index_file;
  LOG_INFO cur;
  File file;
  char fname[FN_REFLEN];
  uint length;
  int cur_dir_len;

  if (!mysql_bin_log.is_open())
    return 0;

  pthread_mutex_lock(mysql_bin_log.get_log_lock());
  mysql_bin_log.lock_index();

  index_file = mysql_bin_log.get_index_file();
  mysql_bin_log.raw_get_current_log(&cur);

  pthread_mutex_unlock(mysql_bin_log.get_log_lock());

  cur_dir_len = dirname_length(cur.log_file_name);
  reinit_io_cache(index_file, READ_CACHE, (my_off_t) 0, 0, 0);

  while ((length = my_b_gets(index_file, fname,
                             sizeof(fname))) > 1)
  {

     int dir_len;
    ulonglong file_length = 0;
    fname[--length] = '\0';

    dir_len = dirname_length(fname);
    length -= dir_len;
    table->field[0]->store(fname + dir_len, length,
                           &my_charset_bin);

    if (!(strncmp(fname+dir_len, cur.log_file_name +
                                 cur_dir_len, length)))
      file_length = cur.pos;
    else
    {
      if ((file = my_open(fname, O_RDONLY|O_SHARE|O_BINARY,
                          MYF(0))) >= 0)
      {
        file_length = (ulonglong)
                my_seek(file, 0L, MY_SEEK_END, MYF(0));
        my_close(file, MYF(0));
      }
    }

    table->field[1]->store(file_length);

    if (schema_table_store_record(thd, table))
    {
      mysql_bin_log.unlock_index();
      return 1;
    }
  }
  mysql_bin_log.unlock_index();
  return 0;

}

int binary_logs_init(void *p)
{
  ST_SCHEMA_TABLE *schema = (ST_SCHEMA_TABLE*) p;
  schema->fields_info = binary_logs_fields;
  schema->fill_table = fill_binary_logs;
  return 0;
}

struct st_mysql_information_schema binary_logs=
{ MYSQL_INFORMATION_SCHEMA_INTERFACE_VERSION };

mysql_declare_plugin(binary_logs)
{
  MYSQL_INFORMATION_SCHEMA_PLUGIN,
  &binary_logs,
  "BINARY_LOGS",
  "Andrew Hutchings (Andrew.Hutchings@Sun.COM)",
  "Lists the binary logs in use",
  PLUGIN_LICENSE_GPL,
  binary_logs_init,
  NULL,
  0x0010,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

