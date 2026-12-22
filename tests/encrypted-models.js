'use strict';
const fs = require('fs'), path = require('path'), crypto = require('crypto'), assert = require('assert');
const [file, dir] = process.argv.slice(2);
const bundle = fs.readFileSync(file);
assert.strictEqual(bundle.length, 128);
const distinct = new Set();
['study/hubert.onnx','voice/en_US-libritts-high.onnx','whisper/tiny.en-encoder.int8.onnx','whisper/tiny.en-decoder.int8.onnx'].forEach((name, i) => {
  const blob = fs.readFileSync(path.join(dir,name+'.enc'));
  assert.strictEqual(blob.slice(0,4).toString(), 'EPM1');
  assert.strictEqual(blob[4], i);
  const key = bundle.slice(32*i,32*i+32);
  distinct.add(key.toString('hex'));
  function open() {
    const cipher = crypto.createDecipheriv('aes-256-gcm',key,blob.slice(5,17));
    cipher.setAAD(blob.slice(0,5));
    cipher.setAuthTag(blob.slice(17,33));
    const data = cipher.update(blob.slice(33));
    cipher.final();
    return data;
  }
  assert(open().equals(fs.readFileSync(path.join(__dirname,'../../app/src/main/assets',name))));
  blob[33] ^= 1;
  assert.throws(open);
});
assert.strictEqual(distinct.size,4);
console.log('Four distinct keys, round trips and tamper rejection passed.');
