"""Flask REST API and serial-reader launcher for SmartPark."""

import logging
import os
import threading
from datetime import date, time
from decimal import Decimal
from typing import Any, Dict, List

import mysql.connector
from flask import Flask, jsonify, request

import cloud
import database
from enregistrer import run_serial_reader

app = Flask(__name__)
logging.basicConfig(
    level=os.getenv("LOG_LEVEL", "INFO").upper(),
    format="%(asctime)s %(levelname)s %(name)s: %(message)s",
)
logger = logging.getLogger(__name__)


def _serialize_row(row: Dict[str, Any]) -> Dict[str, Any]:
    distance = row["distance"]
    if isinstance(distance, Decimal):
        distance = float(distance)
    return {
        "id": int(row["id"]),
        "place": int(row["place"]),
        "distance": distance,
        "etat": row["etat"],
        "date": row["date"].isoformat() if isinstance(row["date"], date) else str(row["date"]),
        "heure": row["heure"].isoformat() if isinstance(row["heure"], time) else str(row["heure"]),
    }


def _serialize_rows(rows: List[Dict[str, Any]]) -> List[Dict[str, Any]]:
    return [_serialize_row(row) for row in rows]


@app.get("/parking")
def get_parking():
    """Return the latest stored state for each space."""
    try:
        return jsonify({"parking": _serialize_rows(database.get_latest_measurements())})
    except (mysql.connector.Error, RuntimeError, ValueError):
        logger.exception("Could not read current parking state")
        return jsonify({"error": "Database unavailable or not configured"}), 503


@app.get("/historique")
def get_historique():
    """Return recent history; limit defaults to 100 and is capped at 1000."""
    raw_limit = request.args.get("limit", "100")
    try:
        limit = int(raw_limit)
    except ValueError:
        return jsonify({"error": "limit must be an integer from 1 to 1000"}), 400
    if limit < 1 or limit > 1000:
        return jsonify({"error": "limit must be an integer from 1 to 1000"}), 400

    try:
        rows = database.get_history(limit)
        return jsonify({"historique": _serialize_rows(rows)})
    except (mysql.connector.Error, RuntimeError, ValueError):
        logger.exception("Could not read measurement history")
        return jsonify({"error": "Database unavailable or not configured"}), 503


def main() -> None:
    """Start serial collection in the background and serve the API."""
    reader = threading.Thread(
        target=run_serial_reader,
        name="smartpark-serial-reader",
        daemon=True,
    )
    reader.start()

    try:
        app.run(
            host=os.getenv("API_HOST", "0.0.0.0"),
            port=int(os.getenv("API_PORT", "5000")),
            threaded=True,
            use_reloader=False,
        )
    finally:
        cloud.close()


if __name__ == "__main__":
    main()
