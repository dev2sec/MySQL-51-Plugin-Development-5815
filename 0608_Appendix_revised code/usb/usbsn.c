#include <mysql/plugin_auth.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

static int usbsn_verify(MYSQL_PLUGIN_VIO *vio, MYSQL_SERVER_AUTH_INFO *info)
{
  unsigned char *pkt;
  int pkt_len;
  size_t buflen=strlen(info->auth_string) + 20;
  char *buf=alloca(buflen);

  my_snprintf(buf, buflen, "S:  SerialNumber=%s\n", info->auth_string);

  if ((pkt_len= vio->read_packet(vio, &pkt)) < 0)
    return CR_ERROR;

  return strstr(pkt, buf) ? CR_OK : CR_ERROR;
}

static struct st_mysql_auth usbsn_handler=
{
  MYSQL_AUTHENTICATION_INTERFACE_VERSION,
  "usbsn",
  usbsn_verify
};

mysql_declare_plugin(usbsn)
{
  MYSQL_AUTHENTICATION_PLUGIN,
  &usbsn_handler,
  "usbsn",
  "Sergei Golubchik",
  "USB Serial Number",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

#include <mysql/client_plugin.h>

static int usbsn_send(MYSQL_PLUGIN_VIO *vio, struct st_mysql *mysql)
{
  int len, res, fd;
  char buf[10240];

  fd=open("/proc/bus/usb/devices", O_RDONLY);
  if (fd == -1)
    return CR_ERROR;

  len= read(fd, buf, sizeof(buf)-1);
  close(fd);
  if (len == 0)
    return CR_ERROR;

  buf[len++]=0;

  res=vio->write_packet(vio, buf, len);

  return res ? CR_ERROR : CR_OK;
}


mysql_declare_client_plugin(AUTHENTICATION)
  "usbsn",
  "Sergei Golubchik",
  "USB Serial Number",
  {0,0,1},
  0,
  NULL,
  usbsn_send 
mysql_end_client_plugin;

