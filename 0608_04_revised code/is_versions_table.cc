#include <mysql_priv.h>

bool schema_table_store_record(THD *thd, TABLE *table);

static ST_FIELD_INFO versions_fields[] =
{
  {"NAME", 30, MYSQL_TYPE_STRING, 0, 0, 0, 0},
  {"VERSION", 10, MYSQL_TYPE_LONG, 0, 0, 0, 0},
  {0, 0, MYSQL_TYPE_NULL, 0, 0, 0, 0}
};

static int fill_versions(THD *thd, TABLE_LIST *tables, COND *cond)
{
  CHARSET_INFO *cs = system_charset_info;
  TABLE *table = tables->table;

  const char *version_str = "MySQL Version ID";
  const char *protocol_str = "MySQL Protocol Version";
  const char *frm_str = "MySQL FRM Version";

  table->field[0]->store(version_str, strlen(version_str), cs);
  table->field[1]->store(MYSQL_VERSION_ID);
  if (schema_table_store_record(thd, table))
    return 1;
  table->field[0]->store(protocol_str, strlen(protocol_str), cs);
  table->field[1]->store(PROTOCOL_VERSION);
  if (schema_table_store_record(thd, table))
    return 1;
  table->field[0]->store(frm_str, strlen(frm_str), cs);
  table->field[1]->store(FRM_VER);
  if (schema_table_store_record(thd, table))
    return 1;
  return 0;
}

static int versions_init(void *p)
{
  ST_SCHEMA_TABLE *schema= (ST_SCHEMA_TABLE*) p;
  schema->fields_info= versions_fields;
  schema->fill_table= fill_versions;
  return 0;
}

static struct st_mysql_information_schema versions =
{ MYSQL_INFORMATION_SCHEMA_INTERFACE_VERSION };

mysql_declare_plugin(versions)
{
  MYSQL_INFORMATION_SCHEMA_PLUGIN,
  &versions,
  "VERSIONS",
  "Andrew Hutchings (Andrew.Hutchings@Sun.COM)",
  "A simple static information schema table",
  PLUGIN_LICENSE_GPL,
  versions_init,
  NULL,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

