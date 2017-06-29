#define MYSQL_SERVER

#include <mysql_priv.h>

bool schema_table_store_record(THD *thd, TABLE *table);

ST_FIELD_INFO user_variables_fields[]=
{
  {"NAME", 255, MYSQL_TYPE_STRING, 0, 0, 0, 0},
  {"VALUE", 65535, MYSQL_TYPE_STRING, 0,
                      MY_I_S_MAYBE_NULL, 0, 0},
  {0, 0, MYSQL_TYPE_NULL, 0, 0, 0, 0}
};

int fill_user_variables(THD *thd, TABLE_LIST *tables,
                        COND *cond)
{
  CHARSET_INFO *cs= system_charset_info;
  TABLE *table= tables->table;
  HASH *user_vars = &thd->user_vars;
  char buf[1024];
  String tmp(buf, sizeof(buf), cs);

  for (ulong idx= 0; idx < user_vars->records; idx++)
  {
    my_bool is_null;
    user_var_entry *current_var =
          (user_var_entry*)hash_element(user_vars, idx);
    String *str = current_var->val_str(&is_null, &tmp,
                                       NOT_FIXED_DEC);
    table->field[0]->store(current_var->name.str,
                           current_var->name.length, cs);
    if (is_null)
      table->field[1]->set_null();
    else
    {
      table->field[1]->set_notnull();
      table->field[1]->store(str->ptr(),
                             str->length(), str->charset());
    }
    if (schema_table_store_record(thd, table))
      return 1;
  }
  return 0;
}

int user_variables_init(void *p)
{
  ST_SCHEMA_TABLE *schema = (ST_SCHEMA_TABLE*) p;
  schema->fields_info = user_variables_fields;
  schema->fill_table = fill_user_variables;
  return 0;
}

struct st_mysql_information_schema user_variables =
{ MYSQL_INFORMATION_SCHEMA_INTERFACE_VERSION };

mysql_declare_plugin(user_variables)
{
  MYSQL_INFORMATION_SCHEMA_PLUGIN,
  &user_variables,
  "USER_VARIABLES",
  "Andrew Hutchings (Andrew.Hutchings@Sun.COM)",
  "Lists the user varables for a session",
  PLUGIN_LICENSE_GPL,
  user_variables_init,
  NULL,
  0x0010,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

