#ifndef STROPS_H
#define STROPS_H

char *join(char **strings, char *separator, int nstrings);
char **split(char *source, char *separator);
char *strcat_sep(char *dest, char *src, char *separator);
char *format_string(const char *format, ...);

#endif // STROPS_H