CREATE DATABASE IF NOT EXISTS smartpark
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE smartpark;

CREATE TABLE IF NOT EXISTS measurements (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  place TINYINT UNSIGNED NOT NULL,
  distance DECIMAL(7, 2) NULL,
  etat ENUM('OCCUPEE', 'LIBRE', 'ERREUR') NOT NULL,
  date DATE NOT NULL,
  heure TIME NOT NULL,
  PRIMARY KEY (id),
  KEY idx_measurements_place_id (place, id),
  CONSTRAINT chk_measurements_place CHECK (place IN (1, 2)),
  CONSTRAINT chk_measurements_state_distance CHECK (
    (etat = 'ERREUR' AND distance IS NULL)
    OR (etat IN ('OCCUPEE', 'LIBRE') AND distance IS NOT NULL)
  )
) ENGINE=InnoDB;
