#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/server/server.h"

#define PORT 3001

/* =========================================================================
   SCENARIO 1: BASIC HEALTH CHECK
   Method: GET /ping
   Description: Simple text structure.
   ========================================================================= */
void ping(Request *req, Response *res)
{
    res_plain(res, "pong");
}

/* =========================================================================
   SCENARIO 2: PATH PARAMETERS (Dinamik URL)
   Method: GET /users/:id
   Description: Example of reading an ID from a URL. (Router support for :id is assumed)
   ========================================================================= */
void get_user_by_id(Request *req, Response *res)
{
    // req->params is filling by router
    variable id_var = getDictVariable_var(req->params, "id");

    if (id_var.type == TYPE_STRING)
    {
        char *user_id = id_var.value.string_v;

        Dict *user = createDict_string("id", user_id);
        addDict_string(user, "name", "Demo User");
        addDict_string(user, "role", "admin");

        res_json(res, user);
        free_dict(user);
    }
    else
    {
        response_status(res, 400);
        res_plain(res, "User ID not found");
    }
}

/* =========================================================================
   SCENARIO 3: QUERY PARAMETERS
   Method: GET /search?q=elma&limit=10
   Description: Reading query params
   ========================================================================= */
void search_product(Request *req, Response *res)
{
    variable q_var = getDictVariable_var(req->query_params, "q");

    Dict *response_data;

    if (q_var.type == TYPE_STRING)
    {
        char *search_term = q_var.value.string_v;
        response_data = createDict_string("status", "searching");
        addDict_string(response_data, "query", search_term);
        addDict_string(response_data, "result_count", "42");
    }
    else
    {
        response_data = createDict_string("status", "list_all");
        addDict_string(response_data, "message", "No query provided, listing all items.");
    }

    res_json(res, response_data);
    free_dict(response_data);
}

/* =========================================================================
   SCENARIO 4: JSON BODY & CALCULATION
   Method: POST /calc/add
   Body: {"a": 10, "b": 20}
   Description: Take json, throw json.
   ========================================================================= */
void calculate_add(Request *req, Response *res)
{
    Dict *body = NULL;
    int result = 0;
    int success = 0;

    if (req->body)
    {
        printf("BODY: %s", req->body);
        body = json_parse(req->body);
        if (body)
        {
            variable a = getDictVariable_var(body, "a");
            variable b = getDictVariable_var(body, "b");
            
            int val_a = (a.type == TYPE_INT) ? a.value.int_v : 0;
            int val_b = (b.type == TYPE_INT) ? b.value.int_v : 0;

            result = val_a + val_b;
            success = 1;
        }
    }

    if (success)
    {
        Dict *resp = createDict_int("result", result);
        addDict_string(resp, "operation", "addition");

        response_status(res, 200);
        res_json(res, resp);
        free_dict(resp);
    }
    else
    {
        response_status(res, 400);
        res_plain(res, "Invalid JSON body. Expected format: {\"a\": 1, \"b\": 2}");
    }

    if (body)
        free_dict(body);
}

/* =========================================================================
   SCENARIO 5: HEADERS & AUTH SIMULATION
   Method: POST /secure
   Header: Authorization: secret-token-123
   Description: Header Control.
   ========================================================================= */
void secure_data(Request *req, Response *res)
{
    variable auth_header = getDictVariable_var(req->header, "Authorization");

    int is_authorized = 0;
    if (auth_header.type == TYPE_STRING)
    {
        if (strcmp(auth_header.value.string_v, "secret-token-123") == 0)
        {
            is_authorized = 1;
        }
    }

    if (is_authorized)
    {
        response_status(res, 200);
        res_plain(res, "Access Granted: Welcome to the secret area!");
    }
    else
    {
        response_status(res, 401); // Unauthorized
        res_plain(res, "Access Denied: Missing or invalid 'Authorization' header.");
    }
}

/* =========================================================================
   MAIN APPLICATION ENTRY
   ========================================================================= */
int main()
{
    Exception *exception = NULL;

    // Server Starting
    Server *app = create_server(PORT, &exception);
    if (exception != NULL)
    {
        char *ex_str = exception_toString(exception);
        fprintf(stderr, "Startup Error: %s\n", ex_str);
        free(ex_str);
        exit(1);
    }

    printf("==========================================\n");
    printf("C-REST Framework Example App Started\n");
    printf("Port: %d\n", PORT);
    printf("==========================================\n");
    printf("Try these endpoints:\n");
    printf("1. GET  /ping\n");
    printf("2. GET  /users/123\n");
    printf("3. GET  /search?q=laptop\n");
    printf("4. POST /calc/add  -> Body: {\"a\":5, \"b\":10}\n");
    printf("5. POST /secure    -> Header: 'Authorization: secret-token-123'\n");
    printf("==========================================\n");

    // Save Routes
    add_route(app, HTTP_GET, "/ping", ping);
    add_route(app, HTTP_GET, "/users/:id", get_user_by_id);
    add_route(app, HTTP_GET, "/search", search_product);
    add_route(app, HTTP_POST, "/calc/add", calculate_add);
    add_route(app, HTTP_POST, "/secure", secure_data);

    // Start listening
    exception = listen_server(app);

    if (exception != NULL)
    {
        char *ex_str = exception_toString(exception);
        fprintf(stderr, "Runtime Error: %s\n", ex_str);
        free(ex_str);
        exit(1);
    }

    return 0;
}