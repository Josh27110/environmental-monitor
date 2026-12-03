const db = require('./db');
console.log(db.prepare('SELECT * FROM reading ORDER BY id DESC LIMIT 10').all());