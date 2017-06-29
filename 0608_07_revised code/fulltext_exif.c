#include <mysql/plugin.h>
#include <libexif/exif-data.h>
#include <stdio.h>
#include <string.h>

static char *exif_path;

static void get_exif_entry(ExifEntry *entry, void *arg)
{
  MYSQL_FTPARSER_PARAM *param = arg;

  exif_entry_get_value(entry, param->doc, param->length);
  param->mysql_parse(param, param->doc, strlen(param->doc));
}

static void get_exif_content(ExifContent *content, void *arg)
{
  exif_content_foreach_entry(content, get_exif_entry, arg);
}

static int exif_parse(MYSQL_FTPARSER_PARAM *param)
{
  ExifData *exif_data;
  ExifMnoteData *maker_notes;
  char buf[4096];
  int path_len, i, mnote_count;

  path_len = snprintf(buf, sizeof(buf), "%s/%.*s", exif_path,
                      param->length, param->doc);

  if (path_len == sizeof(buf) || path_len < 0)
    exif_data = 0;
  else
    exif_data = exif_data_new_from_file(buf);

  if (!exif_data)
    return param->mysql_parse(param, param->doc, param->length);

  param->flags |=  MYSQL_FTFLAGS_NEED_COPY;
  param->doc = buf;
  param->length = sizeof(buf);

  exif_data_foreach_content(exif_data, get_exif_content, param);

  maker_notes = exif_data_get_mnote_data(exif_data);
  mnote_count = exif_mnote_data_count(maker_notes);
  for (i = 0; i < mnote_count; i++)
  {
    if (exif_mnote_data_get_value(maker_notes, i, buf, sizeof(buf)))
      param->mysql_parse(param, buf, strlen(buf));
  }

  return 0;
}

static struct st_mysql_ftparser ft_exif =
{
  MYSQL_FTPARSER_INTERFACE_VERSION,
  exif_parse,
  NULL,
  NULL 
};

static MYSQL_SYSVAR_STR(path, exif_path,
                        PLUGIN_VAR_RQCMDARG | PLUGIN_VAR_MEMALLOC,
                        "The EXIF data path", NULL, NULL, "");

static struct st_mysql_sys_var* exif_system_var[] = 
{
  MYSQL_SYSVAR(path),
  NULL
};

mysql_declare_plugin(ftexif)
{
  MYSQL_FTPARSER_PLUGIN,
  &ft_exif,
  "exif",
  "Andrew Hutchings <Andrew.Hutchings@Sun.COM>",
  "A graphic file EXIF Full-Text Parser",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  NULL,
  exif_system_var,
  NULL
}
mysql_declare_plugin_end;

