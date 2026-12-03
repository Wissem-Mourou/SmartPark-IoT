"""Optional MongoDB Atlas writer."""

import logging
import os
from typing import Any, Mapping, Optional

from pymongo import MongoClient
from pymongo.collection import Collection

logger = logging.getLogger(__name__)
_client: Optional[MongoClient] = None
_collection: Optional[Collection] = None


def _get_collection() -> Optional[Collection]:
    global _client, _collection
    uri = os.getenv("MONGODB_URI")
    if not uri:
        return None

    if _collection is None:
        _client = MongoClient(uri, serverSelectionTimeoutMS=5000)
        _collection = _client[
            os.getenv("MONGODB_DATABASE", "smartpark")
        ][os.getenv("MONGODB_COLLECTION", "measurements")]
    return _collection


def insert_measurement(measurement: Mapping[str, Any]) -> bool:
    """Write a measurement to Atlas, or skip when Atlas is not configured."""
    try:
        collection = _get_collection()
        if collection is None:
            return False

        document = {
            "place": int(measurement["place"]),
            "distance": measurement["distance"],
            "etat": measurement["etat"],
            "date": str(measurement["date"]),
            "heure": str(measurement["heure"]),
        }
        collection.insert_one(document)
        return True
    except Exception:
        logger.exception("MongoDB cloud write failed")
        return False


def close() -> None:
    """Close the optional MongoDB client during a controlled shutdown."""
    global _client, _collection
    if _client is not None:
        _client.close()
    _client = None
    _collection = None
