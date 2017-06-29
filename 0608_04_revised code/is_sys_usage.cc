#include <mysql_priv.h>
#include <sys/sysinfo.h>

bool schema_table_store_record(THD *thd, TABLE *table);

static ST_FIELD_INFO sys_usage_fields[] =
{
  {"RESOURCE", 255, MYSQL_TYPE_STRING, 0, 0, 0, 0},
  {"VALUE", 20, MYSQL_TYPE_LONGLONG, 0, 0, 0, 0},
  {0, 0, MYSQL_TYPE_NULL, 0, 0, 0, 0}
};

#define INSERT(NAME,VALUE)                            \
  table->field[0]->store(NAME, sizeof(NAME)-1, cs);   \
  table->field[1]->store(VALUE);                      \
  if (schema_table_store_record(thd, table))          \
    return 1;

int fill_sys_usage(THD *thd, TABLE_LIST *tables, COND *cond)
{
  CHARSET_INFO *cs= system_charset_info;
  TABLE *table= tables->table;
  rusage rusage;
  rlimit rlimit;

  INSERT("Total physical memory", get_phys_pages() * getpagesize());
  INSERT("Available physical memory", get_avphys_pages() * getpagesize());
  INSERT("Number of CPUs", get_nprocs());

  if (getrusage(RUSAGE_SELF, &rusage))
    return 1;
  INSERT("CPU user time (seconds)",  rusage.ru_utime.tv_sec);
  INSERT("CPU system time (seconds)", rusage.ru_stime.tv_sec);
  INSERT("Block input operations", rusage.ru_inblock);
  INSERT("Block output operations", rusage.ru_oublock);

  if (getrlimit(RLIMIT_AS, &rlimit))
    return 1;
  INSERT("Maximum virtual memory", rlimit.rlim_cur);

  if (getrlimit(RLIMIT_DATA, &rlimit))
    return 1;
  INSERT("Maximum data memory", rlimit.rlim_cur);

  if (getrlimit(RLIMIT_FSIZE, &rlimit))
    return 1;
  INSERT("Maximum file size", rlimit.rlim_cur);

  if (getrlimit(RLIMIT_NOFILE, &rlimit))
    return 1;
  INSERT("Maximum number of files", rlimit.rlim_cur);

  return 0;
}

int sys_usage_init(void *p)
{
  ST_SCHEMA_TABLE *schema= (ST_SCHEMA_TABLE*) p;
  schema->fields_info= sys_usage_fields;
  schema->fill_table= fill_sys_usage;
  return 0;
  }

struct st_mysql_information_schema is_sys_usage =
{ MYSQL_INFORMATION_SCHEMA_INTERFACE_VERSION };

mysql_declare_plugin(is_sys_usage)
{
  MYSQL_INFORMATION_SCHEMA_PLUGIN,
  &is_sys_usage,
  "SYS_USAGE",
  "Andrew Hutchings (Andrew.Hutchings@Sun.COM)",
  "Information about system resource usage",
  PLUGIN_LICENSE_GPL,
  sys_usage_init,
  NULL,
  0x0010,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

