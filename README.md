# SmartPark-IoT

SmartPark is an IoT parking prototype that monitors two parking spaces with an Arduino Uno and two HC-SR04 ultrasonic sensors. The Arduino updates red/green indicators and sends measurements to a Raspberry Pi over USB serial. The Raspberry Pi can run either the Python backend or the alternative C backend. Both store measurements in MariaDB and can optionally copy them to MongoDB Atlas.

## System behavior

- Distance is calculated as `duration × 0.034 / 2` in centimeters.
- Distance at or below 20 cm means `OCCUPEE`; distance above 20 cm means `LIBRE`.
- Missing sensor echoes are represented as `ERREUR`, never as an available space.
- Arduino sends one CSV record per space at 9600 baud: `place,distance_cm,etat`.
- Records are stored in MariaDB with `id`, `place`, `distance`, `etat`, `date`, and `heure` fields. Error rows have a null distance.
- MongoDB Atlas writes are optional and configured separately from local storage.

## Repository layout

```text
Arduino/                         Arduino Uno firmware and setup notes
RaspberryPi/Python_Backend/      Flask API and Python serial collector
RaspberryPi/C_Backend/           C serial collector and REST API alternative
Database/mariadb/                MariaDB schema and setup instructions
Database/mongodb/                MongoDB document structure
Documentation/Architecture/      PlantUML architecture diagrams
Documentation/Rapport/           Project report entry point
Images/                          Project image guidance
```

Android and Web application folders are intentionally outside this repository. Run either the Python or C Raspberry Pi backend, not both at once, because each opens the Arduino serial port.

## Hardware

- Arduino Uno
- Two HC-SR04 ultrasonic sensors
- Four LEDs, one red and one green for each parking space, with current-limiting resistors
- Raspberry Pi 4
- USB cable between Arduino and Raspberry Pi

The sketch contains a proposed pin map because no wiring diagram was provided. Verify the pin assignments in [Arduino/README.md](Arduino/README.md) before wiring. Verify the Raspberry Pi serial device name on the actual host.

## Database setup

Install MariaDB, then create the database and measurement table:

```sh
mariadb -u root -p < Database/mariadb/parking.sql
```

Create a dedicated application user and grant it access to `smartpark` as described in [Database/mariadb/README.md](Database/mariadb/README.md). Set credentials through environment variables for the backend you choose. No database password or Atlas credential is stored in this repository.

## Choose a Raspberry Pi backend

- [Python backend](RaspberryPi/Python_Backend/README.md): Flask, pySerial, MariaDB Connector/Python, and PyMongo.
- [C backend](RaspberryPi/C_Backend/README.md): MariaDB Connector/C, libmicrohttpd, json-c, and MongoDB C driver.

Each component README provides installation, configuration, build/run, and request examples. The API provides `GET /parking` for the latest saved state per space and `GET /historique` for recent readings. The history endpoint accepts an optional `limit` from 1 to 1000 (default 100).

## API response shape

```json
{
  "parking": [
    {"id": 42, "place": 1, "distance": 12.34, "etat": "OCCUPEE", "date": "2026-12-03", "heure": "14:05:06"}
  ]
}
```

The `historique` endpoint uses the same row fields inside an `historique` array. A sensor error has `"distance": null` and `"etat": "ERREUR"`.

## Documentation

The [architecture diagrams](Documentation/Architecture/) describe the implemented data flow and interfaces. The MongoDB document schema is described in [Database/mongodb/collection_structure.md](Database/mongodb/collection_structure.md). The report has not been supplied; see [Documentation/Rapport/README.md](Documentation/Rapport/README.md).
