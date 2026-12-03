"""MariaDB access for SmartPark measurements."""

import os
from typing import Any, Dict, List, Mapping

import mysql.connector


def _connect():
    password = os.getenv("DB_PASSWORD")
    if not password:
        raise RuntimeError("Set DB_PASSWORD before starting the backend")

    return mysql.connector.connect(
        host=os.getenv("DB_HOST", "127.0.0.1"),
        port=int(os.getenv("DB_PORT", "3306")),
        user=os.getenv("DB_USER", "smartpark_app"),
        password=password,
        database=os.getenv("DB_NAME", "smartpark"),
        connection_timeout=5,
    )


def insert_measurement(measurement: Mapping[str, Any]) -> None:
    """Insert a validated measurement using parameterized SQL."""
    query = (
        "INSERT INTO measurements (place, distance, etat, `date`, `heure`) "
        "VALUES (%s, %s, %s, %s, %s)"
    )
    values = (
        measurement["place"],
        measurement["distance"],
        measurement["etat"],
        measurement["date"],
        measurement["heure"],
    )

    connection = _connect()
    try:
        cursor = connection.cursor()
        try:
            cursor.execute(query, values)
            connection.commit()
        finally:
            cursor.close()
    except Exception:
        connection.rollback()
        raise
    finally:
        connection.close()


def get_latest_measurements() -> List[Dict[str, Any]]:
    """Return the most recently inserted row for each parking space."""
    query = (
        "SELECT m.id, m.place, m.distance, m.etat, m.`date`, m.`heure` "
        "FROM measurements AS m "
        "JOIN (SELECT place, MAX(id) AS latest_id FROM measurements "
        "GROUP BY place) AS latest ON latest.latest_id = m.id "
        "ORDER BY m.place"
    )
    connection = _connect()
    try:
        cursor = connection.cursor(dictionary=True)
        try:
            cursor.execute(query)
            return cursor.fetchall()
        finally:
            cursor.close()
    finally:
        connection.close()


def get_history(limit: int) -> List[Dict[str, Any]]:
    """Return at most limit rows, newest first."""
    query = (
        "SELECT id, place, distance, etat, `date`, `heure` "
        "FROM measurements ORDER BY id DESC LIMIT %s"
    )
    connection = _connect()
    try:
        cursor = connection.cursor(dictionary=True)
        try:
            cursor.execute(query, (limit,))
            return cursor.fetchall()
        finally:
            cursor.close()
    finally:
        connection.close()
