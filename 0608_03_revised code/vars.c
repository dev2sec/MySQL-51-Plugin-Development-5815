#include <stdio.h>
#include <mysql/plugin.h>
#include <mysql_version.h>

long long system_var = 0;
long long status_var = 0;

static struct st_mysql_show_var vars_status_var[] =
{
  {"vars_status_var", (char *) &status_var, SHOW_LONGLONG},
  {0, 0, 0}
};


static int sysvar_check(MYSQL_THD thd, struct st_mysql_sys_var *var,
                        void *save, struct st_mysql_value *value)
{
  long long buf;
  value->val_int(value, &buf);
  *(long long*) save = buf;

  if (buf * 2 < status_var || buf > status_var * 3)
    return 0; 
  else
    return 1;
}

static void sysvar_update(MYSQL_THD thd,
                          struct st_mysql_sys_var *var,
                   void *var_ptr, const void *save)
{
  system_var = *(long long *)save;
  status_var = system_var;
}

static MYSQL_SYSVAR_LONGLONG(vars_system, system_var, 0,
                            "A demo system var", sysvar_check,
                             sysvar_update, 0, 0, 123456789, 0);

static struct st_mysql_sys_var* vars_system_var[] = {
  MYSQL_SYSVAR(vars_system)
};

static struct st_mysql_daemon vars_plugin_info =
{ MYSQL_DAEMON_INTERFACE_VERSION };

mysql_declare_plugin(vars)
{
  MYSQL_DAEMON_PLUGIN,
  &vars_plugin_info,
  "vars",
  "Andrew Hutchings",
  "A system and status variables example",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  vars_status_var,
  vars_system_var,
  NULL
}
mysql_declare_plugin_end;

