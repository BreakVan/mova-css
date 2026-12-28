'use strict';

const fs = require('node:fs');
const assert = require('node:assert/strict');
const lacinka = require('./lacinka.cjs');

const maps = fs.readdirSync('maps').filter(x => /^(cs|de)_\w+\.txt$/.test(x)).sort();
assert.equal(maps.length, 18);
const names = ['cstrike', 'gameui', 'serverbrowser', 'vgui', 'platform'];
const files = [
  ...names.map(n => 'resource/' + n + '_english.txt'),
  'resource/motd_default.txt', 'resource/motd_text_default.txt',
  'resource/titles.txt', 'assets/startup_loading.vtf',
  ...maps.map(x => 'maps/' + x),
];
const dict = new Map();
const lines = ['#pragma once'];

function convert(text) {
  const latin = lacinka(text);
  // Source substitutes these at runtime. Never rewrite a command or argument.
  const markers = /%[\w]+%?|\\[a-z]|#[\w-]+/gi;
  assert.deepEqual(latin.match(markers), text.match(markers), text);
  return latin;
}

function dictionary(bytes, name) {
  const text = bytes.toString('utf16le');
  assert(text.startsWith('\uFEFF"lang"'));
  const keys = new Set();
  const rows = text.split('\r\n');
  for (let i = 5; i < rows.length - 3; ++i) {
    const row = rows[i];
    const m = row.match(/^(\t\t"([^"]+)"\t")([^"]*)"$/);
    assert(m, row);
    const key = m[2].toLowerCase();
    assert(!keys.has(key), key);
    keys.add(key);
    const latin = convert(m[3]);
    dict.set(key, [m[3], latin]);
    rows[i] = m[1] + latin + '"';
  }
  if (name === 'serverbrowser') assert(keys.size >= 213 && keys.has('serverbrowser_addserver'));
  console.log(name, keys.size);
  return Buffer.from(rows.join('\r\n'), 'utf16le');
}

function embed(name, bytes) {
  lines.push('static const unsigned char ' + name + '[] = {');
  for (let i = 0; i < bytes.length; i += 64) lines.push(bytes.subarray(i, i + 64).join(',') + ',');
  lines.push('0,0};');
  return name;
}

const original = [], latin = [];
for (const [i, file] of files.entries()) {
  const bytes = fs.readFileSync(file);
  original.push(embed('data' + i, bytes));
  if (i < names.length) {
    const converted = dictionary(bytes, names[i]);
    assert(converted.length < 800000);
    // Shared VGUI and platform dictionaries are merged by key at install time.
    latin.push(i < 3 ? embed('latin' + i, converted) : original[i]);
  } else if (file.endsWith('.vtf')) {
    const texture = fs.readFileSync('assets/startup_loading_lacinka.vtf');
    assert(texture.subarray(0, 64).equals(bytes.subarray(0, 64)));
    assert.equal(texture.length, bytes.length);
    latin.push(embed('latin' + i, texture));
  } else if (i >= 7) {
    latin.push(embed('latin' + i, Buffer.from(convert(bytes.toString('utf8')))));
  } else {
    latin.push(original[i]); // Legacy server greetings are only used during removal.
  }
}

function table(items, dataName, sizeName) {
  lines.push('static const unsigned char *const ' + dataName + '[] = {' + items.join(',') + '};');
  const sizes = items.map(name => 'sizeof(' + name + ')-2');
  lines.push('static const unsigned int ' + sizeName + '[] = {' + sizes.join(',') + '};');
}
table(original, 'packed', 'sizes');
table(latin, 'latinPacked', 'latinSizes');
lines.push('static const wchar_t *const mapNames[] = {', ...maps.map(n => 'L"\\\\' + n + '",'), '};');

function wide(value) {
  return 'L' + JSON.stringify(value).replace(/\\u00([0-9a-f]{2})/g,
    (_, n) => '\\' + parseInt(n, 16).toString(8).padStart(3, '0'));
}
lines.push('static const wchar_t *const tokens[][3] = {');
for (const key of [...dict.keys()].sort())
  lines.push('{' + [key, ...dict.get(key)].map(wide).join(',') + '},');
lines.push('};');
fs.writeFileSync('bundle.h', lines.join('\n'));
