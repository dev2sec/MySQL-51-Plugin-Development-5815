#include <string.h>
#include <mysql/plugin.h>
#include <mysql_version.h>
#include <my_global.h>
#include <my_sys.h>

#define MONITORING_BUFFER 1024

extern ulong thread_id;
extern uint thread_count;
extern ulong max_connections;

static pthread_t monitoring_thread;
static int monitoring_file;

pthread_handler_t monitoring(void *p)
{
  char buffer[MONITORING_BUFFER];
  char time_str[20];
  while(1)
  {
    sleep(5);
    get_date(time_str, GETDATE_DATE_TIME, 0);
    sprintf(buffer, "%s: %u of %lu clients connected, "
            "%lu connections made\n", time_str, thread_count,
            max_connections, thread_id);
    write(monitoring_file, buffer, strlen(buffer));
  }
  return 0;
}

static int monitoring_plugin_init(void *p)
{
  pthread_attr_t attr;
  char monitoring_filename[FN_REFLEN];
  char buffer[MONITORING_BUFFER];
  char time_str[20];

  fn_format(monitoring_filename, "monitor", "", ".log",
            MY_REPLACE_EXT | MY_UNPACK_FILENAME);
  unlink(monitoring_filename);

  monitoring_file = open(monitoring_filename, O_CREAT|O_RDWR, 0600);
  if (monitoring_file < 0)
  {
    fprintf(stderr, "Plugin 'monitoring': "
                    "Could not create file '%s'\n", monitoring_filename);
    return 1;
  }

  get_date(time_str, GETDATE_DATE_TIME, 0);
  sprintf(buffer, "Monitoring started at %s\n", time_str);
  write(monitoring_file, buffer, strlen(buffer));

  pthread_attr_init(&attr);
  pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);

  if (pthread_create(&monitoring_thread, &attr, monitoring, NULL) != 0)
  {
    fprintf(stderr, "Plugin 'monitoring': "
                    "Could not create monitoring thread!\n");
    return 1;
  }

  return 0;
}

static int monitoring_plugin_deinit(void *p)
{
  char buffer[MONITORING_BUFFER];
  char time_str[20];

  pthread_cancel(monitoring_thread);
  pthread_join(monitoring_thread, NULL);

  get_date(time_str, GETDATE_DATE_TIME, 0);
  sprintf(buffer, "Monitoring stopped at %s\n", time_str);
  write(monitoring_file, buffer, strlen(buffer));
  close(monitoring_file);

  return 0;
}

static struct st_mysql_daemon monitoring_plugin =
{ MYSQL_DAEMON_INTERFACE_VERSION };

mysql_declare_plugin(monitoring)
{
  MYSQL_DAEMON_PLUGIN,
  &monitoring_plugin,
  "monitoring",
  "Andrew Hutchings",
  "Daemon monitoring example, monitors MySQL",
  PLUGIN_LICENSE_GPL,
  monitoring_plugin_init,
  monitoring_plugin_deinit,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

