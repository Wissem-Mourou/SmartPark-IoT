# MariaDB

MariaDB stores every valid measurement received by either Raspberry Pi backend. The Python and C implementations use the same `smartpark.measurements` table.

## Requirements

- MariaDB Server
- A database account with permission to create/use the `smartpark` database during setup and insert/select rows afterward

## Create the schema

From a machine with the MariaDB command-line client:

```sh
mariadb -u root -p < Database/mariadb/parking.sql
```

The SQL creates the `smartpark` database and `measurements` table. It does not create a user or set a password; configure a dedicated database user separately and provide its credentials through environment variables.

For a local backend on the same Raspberry Pi, an administrator can create the application account with MariaDB:

```sql
CREATE USER 'smartpark_app'@'localhost' IDENTIFIED BY 'replace-with-a-unique-password';
GRANT SELECT, INSERT ON smartpark.* TO 'smartpark_app'@'localhost';
```

Use the chosen account and password as `DB_USER` and `DB_PASSWORD`. If MariaDB is on a different host, create an account scoped to the backend host instead of `localhost` and configure `DB_HOST` accordingly.

## Table

| Column | Type | Meaning |
| --- | --- | --- |
| `id` | `BIGINT UNSIGNED` | Auto-incremented measurement identifier |
| `place` | `TINYINT UNSIGNED` | Parking-space number, 1 or 2 |
| `distance` | `DECIMAL(7,2)`, nullable | Distance in centimeters; `NULL` for a sensor error |
| `etat` | `ENUM` | `OCCUPEE`, `LIBRE`, or `ERREUR` |
| `date` | `DATE` | Measurement date from the Raspberry Pi host |
| `heure` | `TIME` | Measurement time from the Raspberry Pi host |

Both backends write the same fields. The latest state is the row with the highest `id` for each `place`; history is ordered newest first. Invalid sensor readings are stored with `distance = NULL` and `etat = 'ERREUR'`.
