CREATE TABLE IF NOT EXISTS device (
  id            INTEGER PRIMARY KEY,
  name          TEXT NOT NULL UNIQUE,
  api_key_hash  TEXT NOT NULL UNIQUE,
  location      TEXT,
  registered_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now'))
);

CREATE TABLE IF NOT EXISTS reading (
  id            INTEGER PRIMARY KEY,
  device_id     INTEGER NOT NULL REFERENCES device(id),
  measured_at   TEXT    NOT NULL,
  temperature_c REAL,
  humidity_pct  REAL,
  gas_level     INTEGER NOT NULL CHECK (gas_level BETWEEN 0 AND 100),
  sensor_ok     INTEGER NOT NULL CHECK (sensor_ok IN (0,1)),
  alarm_active  INTEGER NOT NULL CHECK (alarm_active IN (0,1))
);

CREATE INDEX IF NOT EXISTS idx_reading_device_time
  ON reading(device_id, measured_at);