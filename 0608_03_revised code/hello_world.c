#include <stdio.h>
#include <mysql/plugin.h>
#include <mysql_version.h>

static int hello_world_plugin_init(void *p)
{
  fprintf(stderr, "Hello World: "
          "This is a static text daemon example plugin!\n");
  return 0;
}

static struct st_mysql_daemon hello_world_info =
{ MYSQL_DAEMON_INTERFACE_VERSION };

mysql_declare_plugin(hello_world)
{
  MYSQL_DAEMON_PLUGIN,
  &hello_world_info,
  "hello_world",
  "Andrew Hutchings",
  "Daemon hello world example, outputs some static text",
  PLUGIN_LICENSE_GPL,
  hello_world_plugin_init,
  NULL,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

