#define _POSIX_C_SOURCE 200809L

#include "database.h"

#include <microhttpd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static enum MHD_Result queue_json(struct MHD_Connection *connection,
                                  unsigned int status,
                                  char *body) {
  if (body == NULL) {
    body = strdup("{\"error\":\"Database unavailable or not configured\"}");
    status = MHD_HTTP_SERVICE_UNAVAILABLE;
  }
  if (body == NULL) {
    return MHD_NO;
  }

  struct MHD_Response *response = MHD_create_response_from_buffer(
      strlen(body), body, MHD_RESPMEM_MUST_FREE);
  if (response == NULL) {
    free(body);
    return MHD_NO;
  }
  MHD_add_response_header(response, "Content-Type", "application/json; charset=utf-8");
  enum MHD_Result result = MHD_queue_response(connection, status, response);
  MHD_destroy_response(response);
  return result;
}

static enum MHD_Result answer_request(void *context,
                                      struct MHD_Connection *connection,
                                      const char *url,
                                      const char *method,
                                      const char *version,
                                      const char *upload_data,
                                      size_t *upload_data_size,
                                      void **request_context) {
  (void)context;
  (void)version;
  (void)upload_data;
  (void)request_context;

  if (*upload_data_size > 0U) {
    *upload_data_size = 0U;
    return MHD_YES;
  }
  if (strcmp(method, "GET") != 0) {
    return queue_json(connection,
                      MHD_HTTP_METHOD_NOT_ALLOWED,
                      strdup("{\"error\":\"Method not allowed\"}"));
  }

  if (strcmp(url, "/parking") == 0) {
    return queue_json(connection, MHD_HTTP_OK, database_latest_json());
  }
  if (strcmp(url, "/historique") == 0) {
    unsigned int limit = 100U;
    const char *raw_limit =
        MHD_lookup_connection_value(connection, MHD_GET_ARGUMENT_KIND, "limit");
    if (raw_limit != NULL) {
      char *end = NULL;
      unsigned long parsed = strtoul(raw_limit, &end, 10);
      if (end == raw_limit || *end != '\0' || parsed < 1UL || parsed > 1000UL) {
        return queue_json(connection,
                          MHD_HTTP_BAD_REQUEST,
                          strdup("{\"error\":\"limit must be an integer from 1 to 1000\"}"));
      }
      limit = (unsigned int)parsed;
    }
    return queue_json(connection, MHD_HTTP_OK, database_history_json(limit));
  }

  return queue_json(connection,
                    MHD_HTTP_NOT_FOUND,
                    strdup("{\"error\":\"Not found\"}"));
}

struct MHD_Daemon *api_start(unsigned short port) {
  return MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                          (uint16_t)port,
                          NULL,
                          NULL,
                          &answer_request,
                          NULL,
                          MHD_OPTION_END);
}
