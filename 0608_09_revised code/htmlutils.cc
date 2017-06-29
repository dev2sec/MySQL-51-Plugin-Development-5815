#include "ha_html.h"

void write_html(FILE *f, const char *str)
{
  for (; *str; str++)
  {
    switch (*str) {
    case '<': fputs("&lt;", f); break;
    case '>': fputs("&gt;", f); break;
    case '&': fputs("&amp;", f); break;
    case '-': fputs("&ndash;", f); break;
    default: fputc(*str, f); break;
    }
  }
}

int read_html(FILE *f, char *buf)
{
  int c;
  char *start = buf;
  while ((c = fgetc(f)) != '<') {
    if (c == '&') {
      char entity[21];
      fscanf(f, "%20[^;];", entity);
      if (strcmp(entity, "lt") == 0) { c = '<'; }
      else
      if (strcmp(entity, "gt") == 0) { c = '>'; }
      else
      if (strcmp(entity, "amp") == 0) { c = '&'; }
      else
      if (strcmp(entity, "ndash") == 0) { c = '-'; }
    }
    *buf++ = c;
  }
  ungetc(c, f);
  *buf=0;
  return buf - start;
}

int skip_html(FILE *f, const char *pattern)
{
  long old=ftell(f);
  fscanf(f, pattern);
  return ftell(f) - old;
}

