#include <mysql/plugin.h>
#include <mysql_version.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <stdlib.h>

#define show_rusage(X)                                  \
    status->name = #X;                                  \
    status->value = (char*) & (rusage->ru_ ## X);       \
    status->type = SHOW_LONG;                           \
    status++;

static int make_var_array(MYSQL_THD thd, struct st_mysql_show_var* var,
                          char *buff)
{
  struct st_mysql_show_var *status;
  struct rusage *rusage;

  status = thd_alloc(thd, sizeof(*status)*15);
  rusage = (struct rusage*) buff;

  var->value = (char*)status;
  var->type = SHOW_ARRAY;

  if (getrusage(RUSAGE_SELF, rusage) == 0)
  {
    show_rusage(maxrss);
    show_rusage(ixrss);
    show_rusage(idrss);
    show_rusage(minflt);
    show_rusage(majflt);
    show_rusage(nswap);
    show_rusage(inblock);
    show_rusage(oublock);
    show_rusage(msgsnd);
    show_rusage(msgrcv);
    show_rusage(nsignals);
    show_rusage(nvcsw);
    show_rusage(nivcsw);
  }
  status->name = 0;
  return 0;
}

static struct st_mysql_show_var sys_status_var[] =
{
  {"Sys", (char *) &make_var_array, SHOW_FUNC},
  {0, 0, 0}
};

static struct st_mysql_daemon sys_status =
{ MYSQL_DAEMON_INTERFACE_VERSION };

mysql_declare_plugin(sys_status)
{
  MYSQL_DAEMON_PLUGIN,
  &sys_status,
  "sys_status",
  "Sergei Golubchik",
  "Export getrusage() via SHOW STATUS",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  sys_status_var,
  NULL,
  NULL
}
mysql_declare_plugin_end;

