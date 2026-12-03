"""Parse Arduino CSV records and store measurements."""

import logging
import math
import os
import threading
import time
from datetime import datetime
from typing import Any, Dict, Optional

import serial

import cloud
import database

logger = logging.getLogger(__name__)
OCCUPIED_DISTANCE_CM = 20.0


def parse_measurement(line: str) -> Optional[Dict[str, Any]]:
    """Parse '<place>,<distance|INVALID>,<etat>'; reject inconsistent data."""
    fields = line.strip().split(",")
    if len(fields) != 3:
        return None

    try:
        place = int(fields[0])
    except ValueError:
        return None
    if place not in (1, 2):
        return None

    distance_text, reported_state = fields[1].strip(), fields[2].strip()
    if distance_text == "INVALID" and reported_state == "ERREUR":
        distance = None
        state = "ERREUR"
    else:
        try:
            distance = float(distance_text)
        except ValueError:
            return None
        if not math.isfinite(distance) or distance < 0:
            return None
        state = "OCCUPEE" if distance <= OCCUPIED_DISTANCE_CM else "LIBRE"
        if reported_state != state:
            return None

    measured_at = datetime.now()
    return {
        "place": place,
        "distance": distance,
        "etat": state,
        "date": measured_at.strftime("%Y-%m-%d"),
        "heure": measured_at.strftime("%H:%M:%S"),
    }


def process_line(line: str) -> bool:
    """Store one serial record; return False when its format is invalid."""
    measurement = parse_measurement(line)
    if measurement is None:
        logger.warning("Ignoring invalid Arduino record: %r", line.rstrip())
        return False

    try:
        database.insert_measurement(measurement)
    except Exception:
        logger.exception("MariaDB write failed for parking place %s", measurement["place"])

    # Cloud storage is optional and independent of local persistence.
    cloud.insert_measurement(measurement)
    return True


def run_serial_reader(stop_event: Optional[threading.Event] = None) -> None:
    """Read the Arduino serial stream and reconnect after port errors."""
    port = os.getenv("SERIAL_PORT")
    if not port:
        logger.warning("SERIAL_PORT is unset; serial collection is disabled")
        return

    baud_rate = int(os.getenv("SERIAL_BAUD", "9600"))
    while stop_event is None or not stop_event.is_set():
        try:
            logger.info("Opening Arduino serial port %s at %s baud", port, baud_rate)
            with serial.Serial(port, baud_rate, timeout=1) as device:
                while stop_event is None or not stop_event.is_set():
                    raw_line = device.readline()
                    if not raw_line:
                        continue
                    line = raw_line.decode("utf-8", errors="replace").strip()
                    if line:
                        process_line(line)
        except (serial.SerialException, OSError, ValueError):
            logger.exception("Serial connection failed; retrying in 2 seconds")
            if stop_event is not None:
                stop_event.wait(2)
            else:
                time.sleep(2)
