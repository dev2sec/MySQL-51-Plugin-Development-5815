#include <mysql/plugin.h>
#include <stdio.h>
#include <ctype.h>

                           /* ABCDEFGHIJKLMNOPQRSTUVWXYZ */
static const char *codemap = "-123-12--22455-12623-1-2-2";

static int soundex_add_word(MYSQL_FTPARSER_PARAM *param,
                            char *word, int len,
                            MYSQL_FTPARSER_BOOLEAN_INFO *info)
{
  char soundex[4];
  int  soundex_len = 0;
  char ch, prev = 0;
  char *word_end = word+len;
  int (*real_add_word)(MYSQL_FTPARSER_PARAM *, char *, int,
                       MYSQL_FTPARSER_BOOLEAN_INFO *);
  real_add_word = param->ftparser_state;

  for (; word < word_end; word++)
  {
    ch = toupper(*word);
    if (ch < 'A' || ch > 'Z')
      continue;

    if (soundex_len == 0)
    {
      soundex[soundex_len++] = ch;
      continue;
    }
    ch = codemap[ch - 'A'];
    
    if (ch == '-' || ch == prev)
      continue;
    else
      soundex[soundex_len++] = ch;
    if (soundex_len == 4)
      break;
    prev = ch;
  }

  while (soundex_len < 4)
    soundex[soundex_len++] = '0';

  param->flags |= MYSQL_FTFLAGS_NEED_COPY;

  return real_add_word(param, soundex, soundex_len, info);
}

static int soundex_parse(MYSQL_FTPARSER_PARAM *param)
{
  param->ftparser_state = param->mysql_add_word;
  param->mysql_add_word = soundex_add_word;
  return param->mysql_parse(param, param->doc, param->length);
}

static struct st_mysql_ftparser ft_soundex =
{
  MYSQL_FTPARSER_INTERFACE_VERSION,
  soundex_parse,
  NULL,
  NULL
};

mysql_declare_plugin(ftsoundex)
{
  MYSQL_FTPARSER_PLUGIN,
  &ft_soundex,
  "soundex",
  "Andrew Hutchings <Andrew.Hutchings@Sun.COM>",
  "A Full-Text soundex parser",
  PLUGIN_LICENSE_GPL,
  NULL,
  NULL,
  0x0100,
  NULL,
  NULL,
  NULL
}
mysql_declare_plugin_end;
