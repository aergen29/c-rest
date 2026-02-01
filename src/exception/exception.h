#ifndef EXCEPTION_H
#define EXCEPTION_H

typedef enum
{
    EX_OK = 0,

    EX_SOCKET_CREATE,
    EX_SOCKET_BIND,
    EX_SOCKET_LISTEN,
    EX_POLL,
    EX_POLL_FULL,
    EX_HTTP_BODY_READ,
    EX_HTTP_BODY_FORMAT,
    EX_HTTP_HEADER_READ,
    EX_HTTP_CONENCTION_CLOSED,

    EX_MAX_COUNT
} ExceptionType;
typedef struct
{
    ExceptionType type;
    char *message;
    const char *file;
    int line;
} Exception;

Exception *exception_new(ExceptionType type, const char *message, char *file, int line);
#define THROW(type, msg) exception_new(type, msg, __FILE__, __LINE__)
char *exception_toString(Exception *ex);

#endif // !EXCEPTION_H