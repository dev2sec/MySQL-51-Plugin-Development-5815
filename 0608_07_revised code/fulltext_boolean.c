#include <mysql/plugin.h>
#include <stdio.h>
#include <ctype.h>

typedef struct {
  char *start;
  int   len;
  int   yesno;
} WORD;

static char *get_word(WORD *word, char *s, char *end)
{
  word->yesno = 0;
  while (s < end && !isalnum(*s))
    s++;
  word->start = s;
  while (s < end && isalnum(*s))
    s++;
  word->len = s - word->start;
  return s;
}

static int andor_parse(MYSQL_FTPARSER_PARAM *param)
{
  char *end = param->doc + param->length;
  char *s = param->doc;
  WORD word, next;
  MYSQL_FTPARSER_BOOLEAN_INFO bool_info =
    { FT_TOKEN_WORD, 0, 0, 0, 0, 0, 0 };

  s = get_word(&next, s, end);

  for (;;)
  {
    word = next;
    s = get_word(&next, s, end);
    if (word.start >= end)
      return 0;
    if (param->mode == MYSQL_FTPARSER_FULL_BOOLEAN_INFO)
    {
      if (next.start < end &&
          strncasecmp(next.start, "and", next.len) == 0)
      {
        if (word.yesno == 0)
        {
          bool_info.yesno = 0;
          bool_info.type = FT_TOKEN_LEFT_PAREN;
          param->mysql_add_word(param, 0, 0, &bool_info);
          word.yesno = 1;
        }
        s = get_word(&next, s, end);

        if (next.start < end &&
            strncasecmp(next.start, "not", next.len) == 0)
        {
          s = get_word(&next, s, end);
          next.yesno = -1;
        }
        else
          next.yesno = 1;
      }
      else
      if (next.start < end &&
          strncasecmp(next.start, "or", next.len) == 0)
        s = get_word(&next, s, end);

      bool_info.type = FT_TOKEN_WORD;
      bool_info.yesno = word.yesno;
    }

    param->mysql_add_word(param, word.start, word.len,
                          &bool_info);

    if (word.yesno && !next.yesno)
    {
      bool_info.type = FT_TOKEN_RIGHT_PAREN;
      param->mysql_add_word(param, 0, 0, &bool_info);
    }
  }
}


static struct st_mysql_ftparser ft_andor =
{
  MYSQL_FTPARSER_INTERFACE_VERSION,
  andor_parse,
  NULL,
  NULL
};

mysql_declare_plugin(andor)
{
  MYSQL_FTPARSER_PLUGIN,
  &ft_andor,
  "andor",
  "Sergei Golubchik",
  "A Full-Text AND/OR boolean parser",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;
