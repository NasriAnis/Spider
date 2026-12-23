#pragma once

#include <stddef.h>

int strlen(char s[]);
void append(char s[], char n);
int tokenize(char *line, char **argv, int max_args);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t length);
int streq(const char *a, const char *b);
