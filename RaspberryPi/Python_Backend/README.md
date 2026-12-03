# Raspberry Pi Python Backend

Flask REST API and serial collector for the SmartPark Arduino Uno. The C backend is an alternative implementation; run only one backend at a time because both need the Arduino serial port.

## Requirements

- Raspberry Pi OS with Python 3 and a USB connection to the Arduino Uno
- MariaDB Server and the schema in `Database/mariadb/parking.sql`
- Python packages listed in `requirements.txt`
- Optional MongoDB Atlas cluster and connection URI for cloud copies

The Raspberry Pi user must have permission to access the Arduino serial device (often by membership in the `dialout` group on Raspberry Pi OS). Check the actual device name after connecting the board.

## Install

From the repository root, create the MariaDB schema as described in `Database/mariadb/README.md`, then install the Python dependencies:

```sh
cd RaspberryPi/Python_Backend
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

## Configuration

Set the serial port and MariaDB connection through environment variables. The shown serial device is an example; verify it on the Raspberry Pi.

```sh
export SERIAL_PORT=/dev/ttyACM0
export SERIAL_BAUD=9600
export DB_HOST=127.0.0.1
export DB_PORT=3306
export DB_NAME=smartpark
export DB_USER=smartpark_app
export DB_PASSWORD='set-a-local-database-password'
export API_HOST=0.0.0.0
export API_PORT=5000
```

To enable MongoDB Atlas writes, also set `MONGODB_URI`. The optional database and collection names default to `smartpark` and `measurements`:

```sh
export MONGODB_URI='mongodb+srv://<user>:<password>@<cluster>/?retryWrites=true&w=majority'
export MONGODB_DATABASE=smartpark
export MONGODB_COLLECTION=measurements
```

Do not commit real credentials. If `MONGODB_URI` is unset, cloud writes are skipped.

## Run

With the virtual environment active and variables configured:

```sh
python app.py
```

The process starts the serial collector in a background thread and serves the API. Keep the Arduino Serial Monitor closed while the backend is using the serial device. Use a production WSGI server if exposing the API beyond a local project/demo network; Flask's built-in server is used here for simple development setup.

## API

### `GET /parking`

Returns the newest stored row for each space. An empty history produces an empty array.

```json
{
  "parking": [
    {"id": 42, "place": 1, "distance": 12.34, "etat": "OCCUPEE", "date": "2026-12-03", "heure": "14:05:06"},
    {"id": 43, "place": 2, "distance": 35.20, "etat": "LIBRE", "date": "2026-12-03", "heure": "14:05:06"}
  ]
}
```

### `GET /historique`

Returns stored readings newest first. `limit` is optional, defaults to 100, and must be between 1 and 1000.

```sh
curl 'http://<raspberry-pi-address>:5000/historique?limit=20'
```

Example response:

```json
{
  "historique": [
    {"id": 43, "place": 2, "distance": 35.2, "etat": "LIBRE", "date": "2026-12-03", "heure": "14:05:06"}
  ]
}
```

Invalid sensor echoes are stored as `distance: null` and `etat: "ERREUR"`. The API reads MariaDB, so it returns HTTP 503 if the local database is unavailable or not configured. Invalid history limits return HTTP 400.
