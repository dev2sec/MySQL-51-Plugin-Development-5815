#include <mysql_priv.h>

typedef struct st_lookup_field_values
{
  LEX_STRING value1, value2;
  bool value1_is_wildcard, value2_is_wildcard;
} LOOKUP_FIELD_VALUES;

bool calc_lookup_values_from_cond(THD *thd, COND *cond,
           TABLE_LIST *table, LOOKUP_FIELD_VALUES *lookups);
bool schema_table_store_record(THD *thd, TABLE *table);

ST_FIELD_INFO cond_push_fields[] =
{
  {"NUMBER", 10, MYSQL_TYPE_LONG, 0, 0, 0, 0},
  {"TEXT", 100, MYSQL_TYPE_STRING, 0, 0, 0, 0},
  {0, 0, MYSQL_TYPE_NULL, 0, 0, 0, 0}
};

int fill_cond_push(THD *thd, TABLE_LIST *tables, COND *cond)
{
  CHARSET_INFO *cs = system_charset_info;
  TABLE *table = tables->table;
  const char **ptr, *output[] =  {"hello", "world", "this",
                                  "is", "a", "test", 0};
  int num;
  LOOKUP_FIELD_VALUES lookups;

  bzero((char*) &lookups, sizeof(lookups));
  if (calc_lookup_values_from_cond(thd, cond,
                                   tables, &lookups))
    return 0;

  for (num = 0, ptr = output; *ptr; ptr++)
  {
    if (lookups.value1.str &&
        my_strnncoll(cs, (const uchar*)*ptr, strlen(*ptr),
                     (const uchar*)lookups.value1.str,
                     lookups.value1.length))
      continue;

    table->field[0]->store(++num);
    table->field[1]->store(*ptr, strlen(*ptr), cs);
    if (schema_table_store_record(thd, table))
      return 1;
  }
  return 0;
}

int cond_push_init(void *p)
{
  ST_SCHEMA_TABLE *schema = (ST_SCHEMA_TABLE*) p;
  schema->fields_info = cond_push_fields;
  schema->fill_table = fill_cond_push;
  schema->idx_field1 = 1;
  return 0;
}

struct st_mysql_information_schema cond_push=
{ MYSQL_INFORMATION_SCHEMA_INTERFACE_VERSION };

mysql_declare_plugin(cond_push)
{
  MYSQL_INFORMATION_SCHEMA_PLUGIN,
  &cond_push,
  "COND_PUSH",
  "Andrew Hutchings (Andrew.Hutchings@Sun.COM)",
  "A simple condition pushdown demo table",
  PLUGIN_LICENSE_GPL,
  cond_push_init,
  NULL,
  0x0010,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

