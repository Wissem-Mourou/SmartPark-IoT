CC ?= cc
PKG_CONFIG ?= pkg-config
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -D_DEFAULT_SOURCE
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags libmariadb libmicrohttpd json-c libmongoc-1.0)
LDLIBS += $(shell $(PKG_CONFIG) --libs libmariadb libmicrohttpd json-c libmongoc-1.0) -pthread

TARGET := smartpark-c-backend
SOURCES := src/collecteur.c src/database.c src/api.c src/cloud_mongodb.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) src/database.h src/cloud_mongodb.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

clean:
	$(RM) $(TARGET)
