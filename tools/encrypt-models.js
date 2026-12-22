'use strict';
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');

const models = [
  'study/hubert.onnx',
  'voice/en_US-libritts-high.onnx',
  'whisper/tiny.en-encoder.int8.onnx',
  'whisper/tiny.en-decoder.int8.onnx'
];

function pack(keyFile, output) {
  if (path.dirname(keyFile) === output || !fs.existsSync(path.dirname(keyFile)))
    throw new Error("Choose an existing private key directory outside the new pack.");
  const keys = crypto.randomBytes(32 * models.length);
  fs.mkdirSync(output); // Always build into a fresh directory.
  try {
    fs.writeFileSync(keyFile, keys, { flag: 'wx', mode: 0o600 });
    models.forEach((name, index) => {
      const plain = fs.readFileSync(path.join(__dirname, '../../app/src/main/assets', name));
      const aad = Buffer.from([69, 80, 77, 49, index]); // EPM1 + model slot
      const nonce = crypto.randomBytes(12);
      const key = keys.slice(index * 32, index * 32 + 32);
      const cipher = crypto.createCipheriv('aes-256-gcm', key, nonce);
      cipher.setAAD(aad);
      const body = cipher.update(plain);
      cipher.final();
      const dest = path.join(output, name + '.enc');
      fs.mkdirSync(path.dirname(dest), { recursive: true });
      fs.writeFileSync(dest, Buffer.concat([aad, nonce, cipher.getAuthTag(), body]), {flag:'wx'});
      console.log(name + '.enc');
    });
  } finally { keys.fill(0); }
}

const [key, output] = process.argv.slice(2);
if (!key || !output || !/\.key$/i.test(key) || process.argv.length !== 4)
  throw new Error('Usage: node tools/encrypt-models.js PRIVATE.key NEW_DIRECTORY');
pack(path.resolve(key), path.resolve(output));
