#define _POSIX_C_SOURCE 200809L

#include "cloud_mongodb.h"

#include <bson/bson.h>
#include <mongoc/mongoc.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

static mongoc_client_t *client = NULL;
static mongoc_collection_t *collection = NULL;
static int driver_initialized = 0;

int cloud_mongodb_init(void) {
  const char *uri_text = getenv("MONGODB_URI");
  if (uri_text == NULL || uri_text[0] == '\0') {
    fprintf(stderr, "MONGODB_URI is unset; cloud storage is disabled\n");
    return 0;
  }

  mongoc_init();
  driver_initialized = 1;
  bson_error_t uri_error;
  mongoc_uri_t *uri = mongoc_uri_new_with_error(uri_text, &uri_error);
  if (uri == NULL) {
    fprintf(stderr, "Could not parse MONGODB_URI: %s\n", uri_error.message);
    return -1;
  }

  client = mongoc_client_new_from_uri(uri);
  if (client == NULL) {
    fprintf(stderr, "Could not create MongoDB client; cloud storage is disabled\n");
    mongoc_uri_destroy(uri);
    cloud_mongodb_close();
    return -1;
  }
  const char *database_name = getenv("MONGODB_DATABASE");
  const char *collection_name = getenv("MONGODB_COLLECTION");
  collection = mongoc_client_get_collection(
      client,
      database_name != NULL && database_name[0] != '\0' ? database_name : "smartpark",
      collection_name != NULL && collection_name[0] != '\0' ? collection_name : "measurements");
  mongoc_uri_destroy(uri);

  if (client == NULL || collection == NULL) {
    fprintf(stderr, "Could not initialize MongoDB collection; cloud storage is disabled\n");
    cloud_mongodb_close();
    return -1;
  }
  return 1;
}

int cloud_mongodb_insert(const Measurement *measurement) {
  if (collection == NULL || measurement == NULL) {
    return 0;
  }

  bson_t document;
  bson_error_t error;
  bson_init(&document);
  BSON_APPEND_INT32(&document, "place", (int32_t)measurement->place);
  if (measurement->distance_valid) {
    BSON_APPEND_DOUBLE(&document, "distance", measurement->distance_cm);
  } else {
    BSON_APPEND_NULL(&document, "distance");
  }
  BSON_APPEND_UTF8(&document, "etat", measurement->etat);
  BSON_APPEND_UTF8(&document, "date", measurement->date);
  BSON_APPEND_UTF8(&document, "heure", measurement->heure);

  const bool inserted = mongoc_collection_insert_one(
      collection, &document, NULL, NULL, &error);
  if (!inserted) {
    fprintf(stderr, "MongoDB insert failed: %s\n", error.message);
  }
  bson_destroy(&document);
  return inserted ? 1 : -1;
}

void cloud_mongodb_close(void) {
  if (collection != NULL) {
    mongoc_collection_destroy(collection);
    collection = NULL;
  }
  if (client != NULL) {
    mongoc_client_destroy(client);
    client = NULL;
  }
  if (driver_initialized) {
    mongoc_cleanup();
    driver_initialized = 0;
  }
}
