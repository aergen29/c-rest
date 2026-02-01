#ifndef SERVER_H
#define SERVER_H
#include <sys/socket.h>
#include <time.h>
#include "../request/request.h"
#include "../exception/exception.h"

void res_text(Response *res, const char *body, ContentType type);
void res_dict(Response *res, Dict *dict, ContentType type);

#define res_html(res_pointer, body) res_text(res, body, CT_TEXT_HTML)
#define res_plain(res_pointer, body) res_text(res, body, CT_TEXT_PLAIN)
#define res_javascript(res_pointer, body) res_text(res, body, CT_TEXT_JAVASCRIPT)
#define res_css(res_pointer, body) res_text(res, body, CT_TEXT_CSS)
#define res_csv(res_pointer, body) res_text(res, body, CT_TEXT_CSV)
#define res_svg(res_pointer, body) res_text(res, body, CT_IMAGE_SVG)
#define res_yaml(res_pointer, body) res_text(res, body, CT_TEXT_YAML)
#define res_event(res_pointer, body) res_text(res, body, CT_TEXT_EVENT_STREAM)
#define res_markdown(res_pointer, body) res_text(res, body, CT_TEXT_MARKDOWN)

#define res_json(res_pointer, dict) res_dict(res, dict, CT_APPLICATION_JSON)

typedef struct
{
    int port;
    int fd;
    Route *routes;
} Server;


Server *create_server(int port, Exception **exception);
Exception *listen_server(Server *server);
void add_route(Server *server, RequestMethod method, char *path, HandlerFunc handler);
Response *response_status(Response *res, int status);
void response_set_header(Response *res, char *key, char *value);

#endif