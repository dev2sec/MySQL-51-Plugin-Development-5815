#include <mysql/plugin_audit.h>
#include <mysqld_error.h>
#include <stdio.h>
#include <time.h>

static void securlog_log(MYSQL_THD thd, const struct mysql_event *ev)
{
  struct tm t;
  const struct mysql_event_general *event = ev;
  switch (event->general_error_code) {
  case ER_ACCESS_DENIED_ERROR:
  case ER_DBACCESS_DENIED_ERROR:
  case ER_TABLEACCESS_DENIED_ERROR:
  case ER_COLUMNACCESS_DENIED_ERROR:
    localtime_r(&event->general_time, &t);
    fprintf(stderr, "%04d-%02d-%02d %2d:%02d:%02d "
                    "[%s] ERROR %d: %s\n",
            t.tm_year + 1900, t.tm_mon + 1,
            t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec,
            event->general_user, event->general_error_code,
            event->general_command);
  }
}

static struct st_mysql_audit securlog_struct=
{
  MYSQL_AUDIT_INTERFACE_VERSION,
  NULL,
  securlog_log,
  { MYSQL_AUDIT_GENERAL_CLASSMASK }
};

mysql_declare_plugin(securlog)
{
  MYSQL_AUDIT_PLUGIN,
  &securlog_struct,
  "SecurLog",
  "Sergei Golubchik",
  "Log Security Violations",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0001,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

