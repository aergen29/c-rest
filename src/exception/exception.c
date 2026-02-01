#include "exception.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static const char *ExceptionStrings[] = {
    [EX_OK] = "Success",
    [EX_SOCKET_CREATE] = "Socket Creation Failed",
    [EX_SOCKET_BIND] = "Socket Bind Failed",
    [EX_SOCKET_LISTEN] = "Socket Listen Failed",
    [EX_POLL] = "Poll Failed",
    [EX_POLL_FULL] = "Poll Full",
    [EX_HTTP_BODY_READ] = "Http Body Reading Failed",
    [EX_HTTP_BODY_FORMAT] = "Wrong Http Format",
    [EX_HTTP_HEADER_READ] = "Wrong Http Header Format",
    [EX_HTTP_CONENCTION_CLOSED] = "Connection Closed",
};

static const char *exception_type_to_string(ExceptionType type)
{
    if (type < 0 || type >= EX_MAX_COUNT)
        return "Unknown Error";
    return ExceptionStrings[type];
}

Exception *exception_new(ExceptionType type, const char *message, char *file, int line)
{
    Exception *result = (Exception *)malloc(sizeof(Exception));

    if (result == NULL)
    {
        fprintf(stderr, "Critical Error: There is no space for exception!\n");
        exit(1);
    }

    result->type = type;
    result->file = file;
    result->line = line;

    result->message = strdup(message);
    if (result->message == NULL)
    {
        free(result);
        return NULL;
    }

    return result;
}

char *exception_toString(Exception *ex)
{
    const char *typeStr = exception_type_to_string(ex->type);

    const char *format = "%s\t%s\nFile: %s\tLine: %d";

    int required_len = snprintf(NULL, 0, format, typeStr, ex->message, ex->file, ex->line);
    char *result = (char *)malloc(required_len + 1);
    if (result == NULL)
        return NULL;

    snprintf(result, required_len + 1, format, typeStr, ex->message, ex->file, ex->line);
    return result;
}