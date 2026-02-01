#include "server.h"
#include <stddef.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/poll.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <netinet/tcp.h>
#include "../request/request.h"

#define MAX_BODY_LENGTH 8192
#define POLL_COUNT 1024
#define HEADER_BUFFER_SIZE 8192
#define TIMOUT_SEC 60

struct pollfd pollfds[POLL_COUNT];
time_t clients_last[POLL_COUNT];
/* HELPERS */
static void skip_whitespace(char **s)
{
    while (**s != '\0' && (**s == ' ' || **s == '\t'))
        (*s) += 1;
}
int hex2int(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return 0;
}
/* HELPERS END */

/* REQUEST */
/* Header */
static RequestMethod find_request_method(char **buffer)
{
    if (strncmp(*buffer, "POST", 4) == 0)
    {
        *buffer += 4;
        return HTTP_POST;
    }
    if (strncmp(*buffer, "GET", 3) == 0)
    {
        *buffer += 3;
        return HTTP_GET;
    }
    if (strncmp(*buffer, "HEAD", 4) == 0)
    {
        *buffer += 4;
        return HTTP_HEAD;
    }
    if (strncmp(*buffer, "PUT", 3) == 0)
    {
        *buffer += 3;
        return HTTP_PUT;
    }
    if (strncmp(*buffer, "DELETE", 6) == 0)
    {
        *buffer += 6;
        return HTTP_DELETE;
    }
    if (strncmp(*buffer, "CONNECT", 7) == 0)
    {
        *buffer += 7;
        return HTTP_CONNECT;
    }
    if (strncmp(*buffer, "OPTIONS", 7) == 0)
    {
        *buffer += 7;
        return HTTP_OPTIONS;
    }
    if (strncmp(*buffer, "TRACE", 5) == 0)
    {
        *buffer += 5;
        return HTTP_TRACE;
    }
    if (strncmp(*buffer, "PATCH", 5) == 0)
    {
        *buffer += 5;
        return HTTP_PATCH;
    }
    return HTTP_UNKNOWN;
}
static int get_content_length(Dict *header)
{
    variable ct_var = getDictVariable_var(header, "Content-Length");
    if (ct_var.type == TYPE_STRING)
    {
        return atoi(ct_var.value.string_v);
    }
    return -1;
}
static ContentType get_content_type(Dict *header)
{
    variable ct_var = getDictVariable_var(header, "Content-Type");
    char *ct_val = NULL;
    if (ct_var.type == TYPE_STRING)
    {
        ct_val = ct_var.value.string_v;
        for (int i = 1; i < CT_COUNT; i++)
        {
            if (strcasecmp(ct_val, ContentTypeStrings[i]) == 0)
                return (ContentType)i;
        }
    }
    else
    {
        ct_var = getDictVariable_var(header, "content-type");
        ct_val = ct_var.value.string_v;
        if (ct_var.type == TYPE_STRING)
        {
            for (int i = 1; i < CT_COUNT; i++)
            {
                if (strcasecmp(ct_val, ContentTypeStrings[i]) == 0)
                    return (ContentType)i;
            }
        }
    }

    return CT_UNKNOWN;
}
static void get_headers(char **cursor, Dict **header, Exception **err)
{
    *err = NULL;
    char *line_start = *cursor;
    char *line_end = NULL;
    *header = NULL;
    while ((line_end = strstr(line_start, "\r\n")) != NULL)
    {
        line_end[0] = '\0';
        char *colon = strchr(line_start, ':');
        if (colon)
        {
            *colon = '\0';
            char *key = line_start;
            char *value = colon + 1;
            skip_whitespace(&value);
            if (*header == NULL)
                *header = createDict_string(key, value);
            else
                addDict_string(*header, key, value);
            line_start = line_end + 2;
        }
        else
        {
            line_start = line_end + 2;
            break;
        }
    }
    if (line_end == NULL)
    {
        *err = THROW(EX_HTTP_HEADER_READ, "Header could not readed.");
    }
    else
        *cursor = line_start;
}
/* Header End */

/* Path */

static void url_decode(char *url)
{
    if (url == NULL)
        return;

    char *src = url;
    char *dst = url;

    while (*src != '\0')
    {
        if (*src == '%' && isxdigit(src[1]) && isxdigit(src[2]))
        {
            int value = (hex2int(src[1]) << 4) | hex2int(src[2]);
            *dst = (char)value;
            src += 3;
        }
        else if (*src == '+')
        {
            *dst = ' ';
            src++;
        }
        else
        {
            *dst = *src;
            src++;
        }
        dst++;
    }
    *dst = '\0';
}
static Dict *get_query_params(char *cursor)
{
    char *pair_token = cursor;
    char *next_pair;
    Dict *result = NULL;
    while (pair_token != NULL && *pair_token != '\0')
    {
        char *ampersand = strchr(pair_token, '&');
        if (ampersand)
        {
            *ampersand = '\0';
            next_pair = ampersand + 1;
        }
        else
        {
            next_pair = NULL;
        }
        char *equals = strchr(pair_token, '=');
        if (equals)
        {
            *equals = '\0';
            char *key = pair_token;
            char *value = equals + 1;
            url_decode(key);
            url_decode(value);
            if (result == NULL)
                result = createDict_string(key, value);
            else
                addDict_string(result, key, value);
        }
        pair_token = next_pair;
    }
    return result;
}

static char *get_path(char **cursor, char **result, Exception **err)
{
    *err = NULL;
    if (*cursor == NULL || **cursor == '\0')
        return 0;

    (*cursor)++;
    *result = *cursor;
    char *path_query_end = strchr(*cursor, ' ');

    if (path_query_end == NULL)
    {
        *err = THROW(EX_HTTP_BODY_FORMAT, "There is no space character after path.");
        return 0;
    }
    *path_query_end = '\0';
    *cursor = path_query_end + 1;

    char *path_end = strchr(*result, '?');

    if (path_end != NULL)
    {
        *path_end = '\0';
        return path_end + 1;
    }
    return NULL;
}

/* Path End */

static Exception *http_request_reader(Request *request, int fd)
{
    char *buffer_head = (char *)malloc(MAX_BODY_LENGTH + 1);
    request->raw_buffer = buffer_head;
    int recv_len = recv(fd, buffer_head, MAX_BODY_LENGTH, 0);
    if (recv_len == -1)
    {
        return THROW(EX_HTTP_BODY_READ, "");
    }
    if (recv_len == 0)
    {
        return THROW(EX_HTTP_CONENCTION_CLOSED, "Client closed connection");
    }
    buffer_head[recv_len] = '\0';
    char *cursor = buffer_head;

    request->method = find_request_method(&cursor);

    Exception *exception = (Exception *)malloc(sizeof(Exception));
    char *path = NULL;
    char *query_cursor = get_path(&cursor, &path, &exception);
    request->path = path;
    if (exception != NULL)
    {
        return exception;
    }

    if (query_cursor != NULL)
        request->query_params = get_query_params(query_cursor);

    cursor = strstr(cursor, "\r\n");
    *cursor = '\0';
    cursor += 2;
    get_headers(&cursor, &request->header, &exception);
    if (exception != NULL)
    {
        return exception;
    }
    char asd[1024] = {0};
    json_stringify(request->header, asd);
    request->content_type = get_content_type(request->header);

    int content_length = get_content_length(request->header);

    if (content_length > 0)
    {
        long header_size = cursor - buffer_head;

        long total_received = recv_len;

        if (header_size + content_length >= MAX_BODY_LENGTH)
        {
            free(buffer_head);
            request->raw_buffer = NULL;
            return THROW(EX_HTTP_BODY_READ, "Body too large, buffer overflow protected.");
        }

        while (total_received < header_size + content_length)
        {
            int n = recv(fd, buffer_head + total_received, MAX_BODY_LENGTH - total_received, 0);

            if (n <= 0)
            {
                free(buffer_head);
                request->raw_buffer = NULL;
                return THROW(EX_HTTP_BODY_READ, "Connection closed while reading body.");
            }

            total_received += n;
        }

        cursor[content_length] = '\0';
        request->body = cursor;
    }
    else
    {
        request->body = NULL;
    }

    return NULL;
}
/* REQUEST END */

/* RESPONSE */
static int is_route_match(const char *route_path, const char *req_path, Dict **extracted_params)
{
    char *route_copy = strdup(route_path);
    char *req_copy = strdup(req_path);

    char *saveptr_route = NULL;
    char *saveptr_req = NULL;

    char *route_token = strtok_r(route_copy, "/", &saveptr_route);
    char *req_token = strtok_r(req_copy, "/", &saveptr_req);

    int match = 1;
    Dict *temp_params = NULL;

    while (route_token != NULL && req_token != NULL)
    {
        if (route_token[0] == ':')
        {
            char *param_key = route_token + 1;
            char *param_val = req_token;

            if (temp_params == NULL)
                temp_params = createDict_string(param_key, param_val);
            else
                addDict_string(temp_params, param_key, param_val);
        }
        else if (strcmp(route_token, req_token) != 0)
        {
            match = 0;
            break;
        }

        route_token = strtok_r(NULL, "/", &saveptr_route);
        req_token = strtok_r(NULL, "/", &saveptr_req);
    }

    if (route_token != NULL || req_token != NULL)
    {
        match = 0;
    }

    free(route_copy);
    free(req_copy);

    if (match)
    {
        *extracted_params = temp_params;
        return 1;
    }
    else
    {
        if (temp_params)
            free_dict(temp_params);
        return 0;
    }
}

static Route *router_match(Server *server, Request *req)
{
    if (req->path == NULL)
        return NULL;
    Route *current = server->routes;
    while (current != NULL)
    {
        if (current->method == req->method)
        {
            if (is_route_match(current->path, req->path, &req->params))
            {
                return current;
            }
        }
        current = (Route *)current->next;
    }

    return NULL;
}
static void response_init(Response *response, int fd)
{
    response->fd = fd;
    response->status = 200;
    response->header = NULL;
    response->body = NULL;
}
void response_set_header(Response *res, char *key, char *value)
{
    if (res->header == NULL)
    {
        res->header = createDict_string(key, value);
        return;
    }

    if (strcasecmp(key, "Set-Cookie") == 0)
    {
        addDict_string(res->header, key, value);
        return;
    }

    Dict *found = getDictVariable(res->header, key);
    if (found != NULL)
        deleteDictKey(&res->header, key);
    addDict_string(res->header, key, value);
}

Response *response_status(Response *res, int status)
{
    res->status = status;
    return res;
}

void res_text(Response *res, const char *body, ContentType type)
{
    if (type <= CT_UNKNOWN || type >= CT_COUNT)
    {
        type = CT_TEXT_PLAIN;
    }

    const char *mime_type = ContentTypeStrings[type];

    response_set_header(res, "Content-Type", (char *)mime_type);

    if (res->status == 0)
    {
        res->status = 200;
    }

    res->body = body;
    res->body_on_heap = 0;

    if (body != NULL)
    {
        char len_str[32];
        sprintf(len_str, "%ld", strlen(body));
        response_set_header(res, "Content-Length", len_str);
    }
}

void res_dict(Response *res, Dict *dict, ContentType type)
{
    if (type <= CT_UNKNOWN || type >= CT_COUNT)
    {
        type = CT_TEXT_PLAIN;
    }

    const char *mime_type = ContentTypeStrings[type];

    response_set_header(res, "Content-Type", (char *)mime_type);

    if (res->status == 0)
    {
        res->status = 200;
    }

    char *body = (char *)calloc(1, MAX_BODY_LENGTH);
    json_stringify(dict, body);
    res->body = body;

    if (res->body != NULL)
    {
        char len_str[32];
        sprintf(len_str, "%ld", strlen(res->body));
        response_set_header(res, "Content-Length", len_str);
        res->body_on_heap = 1;
    }
    else
    {
        res->body = NULL;
        res->body_on_heap = 0;
    }
}

static const char *get_status_message(int status)
{
    switch (status)
    {
    case 200:
        return "OK";
    case 201:
        return "Created";
    case 204:
        return "No Content";
    case 400:
        return "Bad Request";
    case 401:
        return "Unauthorized";
    case 403:
        return "Forbidden";
    case 404:
        return "Not Found";
    case 500:
        return "Internal Server Error";
    default:
        return "Unknown";
    }
}
static void send_response(Response *res)
{
    char header_buffer[HEADER_BUFFER_SIZE];

    int offset = snprintf(header_buffer, HEADER_BUFFER_SIZE,
                          "HTTP/1.1 %d %s\r\n",
                          res->status,
                          get_status_message(res->status));

    Dict *current = res->header;
    while (current != NULL)
    {
        if (offset >= HEADER_BUFFER_SIZE - 128)
            break;

        if (current->value.type == TYPE_STRING)
        {
            offset += snprintf(header_buffer + offset, HEADER_BUFFER_SIZE - offset,
                               "%s: %s\r\n",
                               current->key,
                               current->value.value.string_v);
        }
        else if (current->value.type == TYPE_INT)
        {
            offset += snprintf(header_buffer + offset, HEADER_BUFFER_SIZE - offset,
                               "%s: %d\r\n",
                               current->key,
                               current->value.value.int_v);
        }

        current = current->next;
    }

    offset += snprintf(header_buffer + offset, HEADER_BUFFER_SIZE - offset, "\r\n");

    send(res->fd, header_buffer, offset, MSG_NOSIGNAL);

    if (res->body != NULL)
    {
        send(res->fd, res->body, strlen(res->body), MSG_NOSIGNAL);
    }

    if (res->body_on_heap == 1 && res->body != NULL)
    {
        free((char *)res->body);
    }
    free_dict(res->header);
    free(res);
}

/* RESPONSE END */

/* ROUTE */
void add_route(Server *server, RequestMethod method, char *path, HandlerFunc handler)
{
    Route *node = (Route *)malloc(sizeof(Route));
    if (node == NULL)
        return;

    node->method = method;
    node->path = strdup(path);
    node->handler = handler;

    node->next = (struct Route *)server->routes;

    server->routes = node;
}
/* ROUTE END */

void send_404(int fd)
{
    Response *res = (Response *)malloc(sizeof(Response));
    if (res == NULL)
        return;

    res->fd = fd;
    res->status = 404;
    res->header = NULL;
    res->body = NULL;

    res->body_on_heap = 0;
    res_html(res, "404 NOT FOUND");

    send_response(res);
}

Server *create_server(int port, Exception **exception)
{
    *exception = NULL;
    struct sockaddr_in addr;
    socklen_t socklen = sizeof(addr);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == 0)
    {
        *exception = THROW(EX_SOCKET_CREATE, "");
        return NULL;
    }
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    int flag = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag));

    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, socklen) < 0)
    {
        *exception = THROW(EX_SOCKET_BIND, "");
        return NULL;
    }
    Server *result = (Server *)malloc(sizeof(Server));
    result->port = port;
    result->fd = fd;
    result->routes = NULL;
    return result;
}

Exception *listen_server(Server *server)
{
    if (listen(server->fd, 4096) < 0)
    {
        return THROW(EX_SOCKET_LISTEN, "");
    }
    pollfds[0].fd = server->fd;
    pollfds[0].events = POLLIN;
    for (int i = 1; i < POLL_COUNT; i++)
        pollfds[i].fd = -1;

    while (1)
    {
        int poll_count = poll(pollfds, POLL_COUNT, 1000);
        if (poll_count == -1)
        {
            return THROW(EX_POLL, "Poll count -1");
        }
        if (poll_count > 0)
        {
            for (int i = 0; i < POLL_COUNT; i++)
            {
                if (pollfds[i].fd == -1 || (pollfds[i].revents & POLLIN) == 0)
                    continue;
                if (i == 0)
                {
                    struct sockaddr_in client_addr;
                    socklen_t client_len = sizeof(client_addr);
                    int new_client_fd = accept(server->fd, (struct sockaddr *)&client_addr, &client_len);

                    int found_slot = 0;
                    for (int j = 1; j < POLL_COUNT; j++)
                    {
                        if (pollfds[j].fd == -1)
                        {
                            pollfds[j].fd = new_client_fd;
                            pollfds[j].events = POLLIN;
                            clients_last[j] = time(NULL);
                            found_slot = 1;
                            break;
                        }
                    }
                    if (!found_slot)
                    {
                        close(new_client_fd);
                    }
                }
                else
                {
                    Request *request = (Request *)calloc(1, sizeof(Request));

                    Exception *exception = http_request_reader(request, pollfds[i].fd);

                    if (exception == NULL)
                    {
                        Route *matched_route = router_match(server, request);

                        Response *response = (Response *)malloc(sizeof(Response));
                        response_init(response, pollfds[i].fd);

                        if (matched_route != NULL)
                        {
                            matched_route->handler(request, response);
                            response_set_header(response, "Connection", "keep-alive");
                            char keep_alive_val[64];
                            sprintf(keep_alive_val, "timeout=%d, max=1000", TIMOUT_SEC);
                            response_set_header(response, "Keep-Alive", keep_alive_val);
                            send_response(response);
                        }
                        else
                        {
                            printf("Route not Found: %s\n", request->path);
                            free(response);
                            send_404(pollfds[i].fd);
                        }
                    }
                    else
                    {
                        if (exception->type != EX_HTTP_CONENCTION_CLOSED)
                        {
                            char *ex_string = exception_toString(exception);
                            printf("%s\n", ex_string);
                            free(ex_string);
                        }

                        free_dict(request->header);
                        free_dict(request->query_params);
                        free_dict(request->params);
                        if (request->raw_buffer)
                            free(request->raw_buffer);
                        free(request);

                        close(pollfds[i].fd);
                        pollfds[i].fd = -1;

                        free(exception);
                        continue;
                    }

                    free_dict(request->header);
                    free_dict(request->query_params);
                    free_dict(request->params);
                    if (request->raw_buffer)
                        free(request->raw_buffer);

                    free(request);

                    clients_last[i] = time(NULL);
                }
            }
        }
        time_t now = time(NULL);
        for (int i = 1; i < POLL_COUNT; i++)
        {
            if (pollfds[i].fd != -1)
            {
                if (difftime(now, clients_last[i]) > TIMOUT_SEC)
                {
                    close(pollfds[i].fd);
                    pollfds[i].fd = -1;
                }
            }
        }
    }
}