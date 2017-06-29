#include <mysql/plugin.h>
#include <stdio.h>
#include <ctype.h>

static int isphpvar(unsigned char x)
{
  return isalnum(x) || x == '_' || (x >= 127 && x <= 255);
}

static int parse_php(MYSQL_FTPARSER_PARAM *param)
{
  char *end = param->doc + param->length;
  char *s = param->doc;
  MYSQL_FTPARSER_BOOLEAN_INFO bool_info =
    { FT_TOKEN_WORD, 0, 0, 0, 0, 0, 0 };

  for (;;)
  {
    int dollar_ok;
    char *word_start;
    while (s < end && !isphpvar(*s) && *s != '$')
      s++;
    if (s >= end)
      break;
    word_start = s;
    dollar_ok = 1;
    while (s < end && isphpvar(*s))
    {
      dollar_ok = 0;
      while (s < end && isphpvar(*s))
        s++;
      if (s >= end-1 || s[0] != ':' || s[1] != ':')
        break;
      s+=2;
      dollar_ok = 1;
    }
    if (s < end && *s == '$' && dollar_ok)
    {
      s++;
      while (s < end && isphpvar(*s))
        s++;
    }
    param->mysql_add_word(param, word_start, s - word_start, &bool_info);
  }

  return 0;
}

static struct st_mysql_ftparser ft_php=
{
  MYSQL_FTPARSER_INTERFACE_VERSION,
  parse_php,
  NULL,
  NULL
};

mysql_declare_plugin(fulltext_demo)
{
  MYSQL_FTPARSER_PLUGIN,
  &ft_php,
  "php_code",
  "Sergei Golubchik",
  "Simple Full-Text Parser for PHP scripts",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;

