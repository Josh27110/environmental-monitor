const express = require('express');
const crypto = require('crypto');              // NEW
const db = require('./db');                    // NEW
const app = express();

app.use(express.json());

app.use(express.static(__dirname + '/public'));

// NEW: hash function and database lookup
const sha256 = (txt) => crypto.createHash('sha256').update(txt).digest('hex');
const findDevice = db.prepare('SELECT id, name FROM device WHERE api_key_hash = ?');
const insertReading = db.prepare(`
  INSERT INTO reading (device_id, measured_at, temperature_c, humidity_pct, gas_level, sensor_ok, alarm_active)
  VALUES (@device_id, @measured_at, @temperature_c, @humidity_pct, @gas_level, @sensor_ok, @alarm_active)`);

const isNum = (v) => typeof v === 'number' && Number.isFinite(v);
const latestReading = db.prepare(`
  SELECT r.id, d.name AS device, r.measured_at, r.temperature_c, r.humidity_pct,
         r.gas_level, r.sensor_ok, r.alarm_active
  FROM reading r JOIN device d ON d.id = r.device_id
  ORDER BY r.measured_at DESC, r.id DESC
  LIMIT 1`);

const listReadings = db.prepare(`
  SELECT r.id, d.name AS device, r.measured_at, r.temperature_c, r.humidity_pct,
         r.gas_level, r.sensor_ok, r.alarm_active
  FROM reading r JOIN device d ON d.id = r.device_id
  ORDER BY r.measured_at DESC, r.id DESC
  LIMIT @limit`);




// NEW: the "security guard"
function requireDeviceKey(req, res, next) {
  const key = req.get('x-api-key');            // read the header
  if (!key) {
    return res.status(401).json({ error: 'missing api key' });
  }
  const device = findDevice.get(sha256(key));  // hash it and look it 
  const insertReading = db.prepare(`
  INSERT INTO reading (device_id, measured_at, temperature_c, humidity_pct, gas_level, sensor_ok, alarm_active)
  VALUES (@device_id, @measured_at, @temperature_c, @humidity_pct, @gas_level, @sensor_ok, @alarm_active)`);

  const isNum = (v) => typeof v === 'number' && Number.isFinite(v);
  
  if (!device) {
    return res.status(401).json({ error: 'invalid api key' });
  }
  req.device = device;                         // remember who it is
  next();                                      // let the request continue
}

app.get('/health', (req, res) => {
  res.json({ ok: true });
});

app.post('/api/readings', requireDeviceKey, (req, res) => {
  const b = req.body || {};
  const sensorOk = b.sensor_ok === true ? 1 : 0;
  const alarm = b.alarm_active === true ? 1 : 0;

  if (!Number.isInteger(b.gas_level) || b.gas_level < 0 || b.gas_level > 100) {
    return res.status(400).json({ error: 'gas_level must be an integer 0-100' });
  }

  let temp = null;
  let hum = null;
  if (sensorOk) {
    if (!isNum(b.temperature_c) || b.temperature_c < -40 || b.temperature_c > 80) {
      return res.status(400).json({ error: 'temperature_c out of range' });
    }
    if (!isNum(b.humidity_pct) || b.humidity_pct < 0 || b.humidity_pct > 100) {
      return res.status(400).json({ error: 'humidity_pct out of range' });
    }
    temp = b.temperature_c;
    hum = b.humidity_pct;
  }

  const info = insertReading.run({
    device_id: req.device.id,
    measured_at: new Date().toISOString(),
    temperature_c: temp,
    humidity_pct: hum,
    gas_level: b.gas_level,
    sensor_ok: sensorOk,
    alarm_active: alarm,
  });

  res.status(201).json({ id: info.lastInsertRowid });
});


app.get('/api/readings/latest', (req, res) => {
  const row = latestReading.get();
  if (!row) {
    return res.status(404).json({ error: 'no readings yet' });
  }
  res.json(row);
});

app.get('/api/readings', (req, res) => {
  let limit = parseInt(req.query.limit, 10);
  if (!Number.isInteger(limit) || limit < 1) limit = 100;
  limit = Math.min(limit, 1000);
  res.json(listReadings.all({ limit }));
});

const port = process.env.PORT || 3000;
app.listen(port, () => {
  console.log(`Server listening on port ${port}`);
});