const crypto = require('crypto');
const db = require('./db');

const name = process.argv[2];
const location = process.argv[3] || null;
if (!name) { console.error('Usage: node seed-device.js <name> [location]'); process.exit(1); }

const apiKey = crypto.randomBytes(32).toString('hex');
const hash = crypto.createHash('sha256').update(apiKey).digest('hex');

db.prepare('INSERT INTO device (name, api_key_hash, location) VALUES (?, ?, ?)')
  .run(name, hash, location);

console.log('API KEY (save it now, it is never shown again):');
console.log(apiKey);