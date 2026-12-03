#ifndef SMARTPARK_CLOUD_MONGODB_H
#define SMARTPARK_CLOUD_MONGODB_H

#include "database.h"

int cloud_mongodb_init(void);
int cloud_mongodb_insert(const Measurement *measurement);
void cloud_mongodb_close(void);

#endif
