#define _POSIX_C_SOURCE 200809L

#include "database.h"

#include <json-c/json.h>
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MYSQL *open_connection(void) {
  const char *password = getenv("DB_PASSWORD");
  if (password == NULL || password[0] == '\0') {
    fprintf(stderr, "Set DB_PASSWORD before starting the C backend\n");
    return NULL;
  }

  const char *host = getenv("DB_HOST");
  const char *user = getenv("DB_USER");
  const char *database = getenv("DB_NAME");
  const char *port_text = getenv("DB_PORT");
  unsigned long port = 3306UL;
  if (port_text != NULL && port_text[0] != '\0') {
    char *end = NULL;
    port = strtoul(port_text, &end, 10);
    if (end == port_text || *end != '\0' || port == 0UL || port > 65535UL) {
      fprintf(stderr, "Invalid DB_PORT value\n");
      return NULL;
    }
  }

  MYSQL *connection = mysql_init(NULL);
  if (connection == NULL) {
    fprintf(stderr, "Could not initialize MariaDB client\n");
    return NULL;
  }
  unsigned int timeout_seconds = 5U;
  mysql_options(connection, MYSQL_OPT_CONNECT_TIMEOUT, &timeout_seconds);

  if (mysql_real_connect(connection,
                         host != NULL ? host : "127.0.0.1",
                         user != NULL ? user : "smartpark_app",
                         password,
                         database != NULL ? database : "smartpark",
                         (unsigned int)port,
                         NULL,
                         0UL) == NULL) {
    fprintf(stderr, "MariaDB connection failed: %s\n", mysql_error(connection));
    mysql_close(connection);
    return NULL;
  }
  return connection;
}

int database_insert_measurement(const Measurement *measurement) {
  if (measurement == NULL || measurement->place < 1U || measurement->place > 2U ||
      measurement->etat == NULL) {
    return -1;
  }

  const char *expected_state = NULL;
  if (!measurement->distance_valid) {
    expected_state = "ERREUR";
  } else {
    expected_state = measurement->distance_cm <= 20.0 ? "OCCUPEE" : "LIBRE";
  }
  if (strcmp(measurement->etat, expected_state) != 0) {
    fprintf(stderr, "Refusing inconsistent measurement state\n");
    return -1;
  }

  char query[512];
  // All interpolated strings are generated or validated locally.
  if (measurement->distance_valid) {
    const int length = snprintf(query,
                                sizeof(query),
                                "INSERT INTO measurements "
                                "(place, distance, etat, `date`, `heure`) "
                                "VALUES (%u, %.2f, '%s', '%s', '%s')",
                                measurement->place,
                                measurement->distance_cm,
                                measurement->etat,
                                measurement->date,
                                measurement->heure);
    if (length < 0 || (size_t)length >= sizeof(query)) {
      return -1;
    }
  } else {
    const int length = snprintf(query,
                                sizeof(query),
                                "INSERT INTO measurements "
                                "(place, distance, etat, `date`, `heure`) "
                                "VALUES (%u, NULL, '%s', '%s', '%s')",
                                measurement->place,
                                measurement->etat,
                                measurement->date,
                                measurement->heure);
    if (length < 0 || (size_t)length >= sizeof(query)) {
      return -1;
    }
  }
  MYSQL *connection = open_connection();
  if (connection == NULL) {
    return -1;
  }
  const int result = mysql_query(connection, query);
  if (result != 0) {
    fprintf(stderr, "MariaDB insert failed: %s\n", mysql_error(connection));
  }
  mysql_close(connection);
  return result == 0 ? 0 : -1;
}

static void add_measurement(json_object *array, MYSQL_ROW row) {
  json_object *item = json_object_new_object();
  json_object_object_add(item, "id", json_object_new_uint64(strtoull(row[0], NULL, 10)));
  json_object_object_add(item, "place", json_object_new_int(atoi(row[1])));
  if (row[2] == NULL) {
    json_object_object_add(item, "distance", NULL);
  } else {
    json_object_object_add(item, "distance", json_object_new_double(strtod(row[2], NULL)));
  }
  json_object_object_add(item, "etat", json_object_new_string(row[3]));
  json_object_object_add(item, "date", json_object_new_string(row[4]));
  json_object_object_add(item, "heure", json_object_new_string(row[5]));
  json_object_array_add(array, item);
}

static char *query_measurements_json(const char *query, const char *array_name) {
  MYSQL *connection = open_connection();
  if (connection == NULL) {
    return NULL;
  }
  if (mysql_query(connection, query) != 0) {
    fprintf(stderr, "MariaDB query failed: %s\n", mysql_error(connection));
    mysql_close(connection);
    return NULL;
  }

  MYSQL_RES *result = mysql_store_result(connection);
  if (result == NULL) {
    fprintf(stderr, "MariaDB result failed: %s\n", mysql_error(connection));
    mysql_close(connection);
    return NULL;
  }

  json_object *root = json_object_new_object();
  json_object *array = json_object_new_array();
  MYSQL_ROW row;
  while ((row = mysql_fetch_row(result)) != NULL) {
    add_measurement(array, row);
  }
  json_object_object_add(root, array_name, array);

  const char *serialized = json_object_to_json_string_ext(root, JSON_C_TO_STRING_PLAIN);
  char *copy = serialized != NULL ? strdup(serialized) : NULL;
  json_object_put(root);
  mysql_free_result(result);
  mysql_close(connection);
  return copy;
}

char *database_latest_json(void) {
  const char *query =
      "SELECT m.id, m.place, m.distance, m.etat, m.`date`, m.`heure` "
      "FROM measurements AS m "
      "JOIN (SELECT place, MAX(id) AS latest_id FROM measurements GROUP BY place) "
      "AS latest ON latest.latest_id = m.id ORDER BY m.place";
  return query_measurements_json(query, "parking");
}

char *database_history_json(unsigned int limit) {
  if (limit < 1U || limit > 1000U) {
    return NULL;
  }
  char query[256];
  const int written = snprintf(
      query,
      sizeof(query),
      "SELECT id, place, distance, etat, `date`, `heure` "
      "FROM measurements ORDER BY id DESC LIMIT %u",
      limit);
  if (written < 0 || (size_t)written >= sizeof(query)) {
    return NULL;
  }
  return query_measurements_json(query, "historique");
}
