#ifndef SMARTPARK_DATABASE_H
#define SMARTPARK_DATABASE_H

#include <stdbool.h>

typedef struct {
  unsigned int place;
  bool distance_valid;
  double distance_cm;
  const char *etat;
  char date[11];
  char heure[9];
} Measurement;

int database_insert_measurement(const Measurement *measurement);
char *database_latest_json(void);
char *database_history_json(unsigned int limit);

#endif
