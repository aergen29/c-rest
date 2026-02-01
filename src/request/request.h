#ifndef REQUEST_H
#define REQUEST_H
#include "../libs/c_dict/src/dict.h"
#include "../libs/c_dict/src/json.h"

typedef enum
{
    HTTP_GET = 0,
    HTTP_HEAD,
    HTTP_POST,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_CONNECT,
    HTTP_OPTIONS,
    HTTP_TRACE,
    HTTP_PATCH,
    HTTP_UNKNOWN
} RequestMethod;

typedef enum
{
    CT_UNKNOWN = 0,
    CT_TEXT_PLAIN,
    CT_APPLICATION_JSON,
    CT_TEXT_HTML,
    CT_TEXT_JAVASCRIPT,
    CT_APPLICATION_FORM,
    CT_TEXT_CSS,
    CT_IMAGE_SVG,
    CT_APPLICATION_XML,
    CT_TEXT_CSV,
    CT_TEXT_YAML,
    CT_TEXT_EVENT_STREAM,
    CT_TEXT_MARKDOWN,
    CT_COUNT
} ContentType;

typedef struct
{
    RequestMethod method;
    ContentType content_type;
    const char *path;
    Dict *header;
    Dict *query_params;
    Dict *params;
    char *body;
    char *raw_buffer;
} Request;

typedef struct
{
    int status;
    int fd;
    int body_on_heap;
    Dict *header;
    const char *body;
} Response;

typedef void (*HandlerFunc)(Request *req, Response *res);

typedef struct
{
    RequestMethod method;
    const char *path;
    HandlerFunc handler;
    struct Route *next;
} Route;

extern const char *ContentTypeStrings[];

#endif