#pragma once

char *xstrdup(char *s);
char **dup_argv(int argc, char **argv);
void free_argv(int argc, char **argv);
