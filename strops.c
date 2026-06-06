// common string operations

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

#include "strops.h"
#include "chat.h"

/* Python-like join function. Given an array of strings, and the number of strings,
   return a new string that is the concatenation of the strings in the array,
   separated by the separator string. The caller is responsible for freeing
   the returned string.
*/
char *join(char **strings, char *separator, int nstrings){
    if (nstrings == 0){
        char *result = malloc(1);
        if (result == NULL){
            perror("malloc fail\n");
            exit(1);
        }
        result[0] = '\0';
        return result;
    }
    char *result = malloc((strlen(strings[0]) + 1) * sizeof(char));
    if (result == NULL){
        perror("malloc fail\n");
        exit(1);
    }
    memset(result, 0, (strlen(strings[0]) + 1) * sizeof(char));
    strncpy(result, strings[0], strlen(strings[0]));
    for (int i = 1; i < nstrings; i++){
        char *tmp = realloc(result, strlen(result) + strlen(separator) + strlen(strings[i]) + 1);
        if (tmp == NULL){
            perror("realloc fail\n");
            exit(1);
        }
        result = tmp;
        strcat(result, separator);
        strcat(result, strings[i]);
    }
    return result;
}

// Python-like split function. Given a string and a separator, 
// return an array of strings that are the result of splitting 
// the string by the separator. The array is NULL-terminated.
// The caller is responsible for freeing the returned array, 
// but not the strings in the array (they are pointers to the original string).
char **split(char *source, char *separator){
    char **result = malloc(sizeof(char*));
    if (result == NULL){
        perror("malloc fail\n");
        exit(1);
    }
    int count = 0;
    char *token = strtok(source, separator);
    while (token != NULL){
        char **tmp = realloc(result, (count + 1) * sizeof(char*));
        if (tmp == NULL){
            perror("realloc fail\n");
            exit(1);
        }
        result = tmp;
        result[count++] = token;
        token = strtok(NULL, separator);
    }
    // add NULL terminator to the end of the array
    char **tmp = realloc(result, (count + 1) * sizeof(char*));
    if (tmp == NULL){
        perror("realloc fail\n");
        exit(1);
    }
    result = tmp;
    result[count] = NULL;
    return result;
}

// concatenate dest and src with separator in between, return a new string
char *strcat_sep(char *dest, char *src, char *separator){
    char *result = malloc((strlen(dest) + strlen(separator) + strlen(src) + 1) * sizeof(char));
    if (result == NULL){
        perror("malloc fail\n");
        exit(1);
    }
    memset(result, 0, (strlen(dest) + strlen(separator) + strlen(src) + 1) * sizeof(char));
    strncpy(result, dest, strlen(dest));
    strcat(result, separator);
    strcat(result, src);
    return result;
}

// format a string with variable arguments, return a new string
char *format_string(const char *format, ...){
    va_list args;
    va_start(args, format);
    char *result = malloc(MAX_MESSAGE_LENGTH * sizeof(char));
    if (result == NULL){
        perror("malloc fail\n");
        exit(1);
    }
    memset(result, 0, MAX_MESSAGE_LENGTH * sizeof(char));
    vsnprintf(result, MAX_MESSAGE_LENGTH, format, args);
    va_end(args);
    return result;
}