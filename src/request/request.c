#include "request.h"

const char *ContentTypeStrings[] = {
    [CT_UNKNOWN] = "",
    [CT_TEXT_PLAIN] = "text/plain",
    [CT_APPLICATION_JSON] = "application/json",
    [CT_TEXT_HTML] = "text/html",
    [CT_TEXT_JAVASCRIPT] = "text/javascript",
    [CT_APPLICATION_FORM] = "application/x-www-form-urlencoded",
    [CT_TEXT_CSS] = "text/css",
    [CT_IMAGE_SVG] = "image/svg+xml",
    [CT_APPLICATION_XML] = "application/xml",
    [CT_TEXT_CSV] = "text/csv",
    [CT_TEXT_YAML] = "text/yaml",
    [CT_TEXT_EVENT_STREAM] = "text/event-stream",
    [CT_TEXT_MARKDOWN] = "text/markdown"};
