#define _POSIX_C_SOURCE 200809L

#include "cloud_mongodb.h"
#include "database.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <microhttpd.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

struct MHD_Daemon *api_start(unsigned short port);

static volatile sig_atomic_t keep_running = 1;

static void handle_signal(int signal_number) {
  (void)signal_number;
  keep_running = 0;
}

static int configure_serial(const char *device_path) {
  int fd = open(device_path, O_RDONLY | O_NOCTTY);
  if (fd < 0) {
    perror("Could not open SERIAL_PORT");
    return -1;
  }

  struct termios settings;
  if (tcgetattr(fd, &settings) != 0) {
    perror("Could not read serial settings");
    close(fd);
    return -1;
  }
  cfmakeraw(&settings);
  cfsetispeed(&settings, B9600);
  cfsetospeed(&settings, B9600);
  settings.c_cflag |= (CLOCAL | CREAD);
  settings.c_cflag &= ~CSTOPB;
  settings.c_cflag &= ~PARENB;
  settings.c_cflag &= ~CSIZE;
  settings.c_cflag |= CS8;
  settings.c_cc[VMIN] = 0;
  settings.c_cc[VTIME] = 10;
  if (tcsetattr(fd, TCSANOW, &settings) != 0) {
    perror("Could not configure serial port");
    close(fd);
    return -1;
  }
  tcflush(fd, TCIFLUSH);
  return fd;
}

static char *trim_field(char *value) {
  while (isspace((unsigned char)*value)) {
    ++value;
  }
  char *end = value + strlen(value);
  while (end > value && isspace((unsigned char)end[-1])) {
    --end;
  }
  *end = '\0';
  return value;
}

static int parse_record(char *line, Measurement *measurement) {
  char *first_separator = strchr(line, ',');
  if (first_separator == NULL) {
    return -1;
  }
  *first_separator = '\0';
  char *distance_text = first_separator + 1;
  char *second_separator = strchr(distance_text, ',');
  if (second_separator == NULL) {
    return -1;
  }
  *second_separator = '\0';
  char *place_text = trim_field(line);
  distance_text = trim_field(distance_text);
  char *state_text = trim_field(second_separator + 1);
  if (place_text[0] == '\0' || distance_text[0] == '\0' || state_text[0] == '\0' ||
      strchr(state_text, ',') != NULL) {
    return -1;
  }

  char *end = NULL;
  errno = 0;
  long place = strtol(place_text, &end, 10);
  if (errno != 0 || end == place_text || *end != '\0' || place < 1L || place > 2L) {
    return -1;
  }
  measurement->place = (unsigned int)place;

  if (strcmp(distance_text, "INVALID") == 0 && strcmp(state_text, "ERREUR") == 0) {
    measurement->distance_valid = false;
    measurement->distance_cm = 0.0;
    measurement->etat = "ERREUR";
  } else {
    errno = 0;
    end = NULL;
    double distance = strtod(distance_text, &end);
    if (errno != 0 || end == distance_text || *end != '\0' || !isfinite(distance) || distance < 0.0) {
      return -1;
    }
    const char *calculated_state = distance <= 20.0 ? "OCCUPEE" : "LIBRE";
    if (strcmp(state_text, calculated_state) != 0) {
      return -1;
    }
    measurement->distance_valid = true;
    measurement->distance_cm = distance;
    measurement->etat = calculated_state;
  }

  const time_t now = time(NULL);
  struct tm local_time;
  if (now == (time_t)-1 || localtime_r(&now, &local_time) == NULL ||
      strftime(measurement->date, sizeof(measurement->date), "%Y-%m-%d", &local_time) == 0U ||
      strftime(measurement->heure, sizeof(measurement->heure), "%H:%M:%S", &local_time) == 0U) {
    return -1;
  }
  return 0;
}

static unsigned short api_port_from_environment(void) {
  const char *value = getenv("API_PORT");
  if (value == NULL || value[0] == '\0') {
    return 5000U;
  }
  char *end = NULL;
  unsigned long port = strtoul(value, &end, 10);
  if (end == value || *end != '\0' || port == 0UL || port > 65535UL) {
    fprintf(stderr, "Invalid API_PORT; using 5000\n");
    return 5000U;
  }
  return (unsigned short)port;
}

int main(void) {
  const char *serial_path = getenv("SERIAL_PORT");
  if (serial_path == NULL || serial_path[0] == '\0') {
    fprintf(stderr, "Set SERIAL_PORT, for example /dev/ttyACM0\n");
    return EXIT_FAILURE;
  }

  int serial_fd = configure_serial(serial_path);
  if (serial_fd < 0) {
    return EXIT_FAILURE;
  }

  struct MHD_Daemon *api = api_start(api_port_from_environment());
  if (api == NULL) {
    fprintf(stderr, "Could not start REST API\n");
    close(serial_fd);
    return EXIT_FAILURE;
  }

  (void)cloud_mongodb_init();
  signal(SIGINT, handle_signal);
  signal(SIGTERM, handle_signal);
  fprintf(stderr, "SmartPark C backend is collecting on %s at 9600 baud\n", serial_path);

  char line[128];
  size_t used = 0U;
  bool discard_line = false;
  while (keep_running) {
    char byte;
    ssize_t count = read(serial_fd, &byte, 1U);
    if (count < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("Serial read failed");
      break;
    }
    if (count == 0) {
      continue;
    }
    if (byte == '\r') {
      continue;
    }
    if (byte != '\n') {
      if (used + 1U < sizeof(line)) {
        line[used++] = byte;
      } else {
        discard_line = true;
      }
      continue;
    }

    line[used] = '\0';
    if (!discard_line && used > 0U) {
      Measurement measurement = {0};
      if (parse_record(line, &measurement) != 0) {
        fprintf(stderr, "Ignoring malformed Arduino record\n");
      } else {
        if (database_insert_measurement(&measurement) != 0) {
          fprintf(stderr, "Measurement was not saved to MariaDB\n");
        }
        (void)cloud_mongodb_insert(&measurement);
      }
    }
    used = 0U;
    discard_line = false;
  }

  MHD_stop_daemon(api);
  cloud_mongodb_close();
  close(serial_fd);
  return EXIT_SUCCESS;
}
