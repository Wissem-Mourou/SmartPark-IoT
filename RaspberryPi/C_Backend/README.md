# Raspberry Pi C Backend

Standalone C alternative to the Python backend. It reads the Arduino CSV stream, stores the same measurements in MariaDB, optionally mirrors them to MongoDB Atlas, and serves the same two REST endpoints. Run only one backend at a time so they do not compete for the Arduino serial device.

## Requirements

- Raspberry Pi OS or another Linux system with a connected Arduino Uno
- MariaDB Server and the schema in `Database/mariadb/parking.sql`
- A C11 compiler, `make`, and `pkg-config`
- Development packages for MariaDB Connector/C, GNU libmicrohttpd, json-c, and the MongoDB C driver

On Debian/Raspberry Pi OS, install the build tools and development packages with:

```sh
sudo apt update
sudo apt install build-essential pkg-config libmariadb-dev libmicrohttpd-dev libjson-c-dev libmongoc-dev
```

The Raspberry Pi user must have permission to read the serial device (often by membership in the `dialout` group). Confirm the device name on the target system.

## Build

From this directory:

```sh
make
```

This creates `smartpark-c-backend`. Run `make clean` to remove it.

## Configuration and execution

Provide the serial device and MariaDB connection through environment variables. The serial path below is an example to verify on the target Raspberry Pi.

```sh
export SERIAL_PORT=/dev/ttyACM0
export DB_HOST=127.0.0.1
export DB_PORT=3306
export DB_NAME=smartpark
export DB_USER=smartpark_app
export DB_PASSWORD='set-a-local-database-password'
export API_PORT=5000
./smartpark-c-backend
```

Set `MONGODB_URI` to enable Atlas cloud writes. `MONGODB_DATABASE` and `MONGODB_COLLECTION` are optional and default to `smartpark` and `measurements`. Without the URI, cloud storage is disabled. Keep credentials outside the repository. Stop the backend with Ctrl+C.

## Serial protocol

The collector expects newline-terminated CSV at 9600 baud:

```text
1,12.34,OCCUPEE
2,35.20,LIBRE
1,INVALID,ERREUR
```

It recomputes the occupied/free state using the 20 cm threshold and ignores inconsistent or malformed records. Sensor errors are stored as `distance = NULL`, `etat = ERREUR`.

## API

The C and Python implementations have the same API and response fields.

- `GET /parking` — latest MariaDB record for each place.
- `GET /historique` — history newest first; optional `limit` from 1 to 1000, default 100.

Example:

```sh
curl 'http://<raspberry-pi-address>:5000/parking'
curl 'http://<raspberry-pi-address>:5000/historique?limit=20'
```

Example response:

```json
{
  "parking": [
    {"id": 42, "place": 1, "distance": 12.34, "etat": "OCCUPEE", "date": "2026-12-03", "heure": "14:05:06"}
  ]
}
```

When MariaDB cannot be reached, the endpoints return HTTP 503 with a JSON error. Invalid limits return HTTP 400. The service listens on all network interfaces at the configured port; restrict network access appropriately for your environment.
