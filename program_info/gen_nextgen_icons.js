'use strict';

// Renders the Nextgen icon (rounded dark square + gradient "N") to
// PNG, ICO and ICNS without any image library.
// usage: node program_info/gen_nextgen_icons.js

const fs = require('fs');
const path = require('path');
const zlib = require('zlib');

function crc32(buffer) {
  let table = crc32.table;
  if (!table) {
    table = crc32.table = new Uint32Array(256);
    for (let n = 0; n < 256; n += 1) {
      let c = n;
      for (let k = 0; k < 8; k += 1) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
      table[n] = c >>> 0;
    }
  }
  let crc = 0xffffffff;
  for (const byte of buffer) crc = table[(crc ^ byte) & 0xff] ^ (crc >>> 8);
  return (crc ^ 0xffffffff) >>> 0;
}

function chunk(type, data) {
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length);
  const body = Buffer.concat([Buffer.from(type, 'ascii'), data]);
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(body));
  return Buffer.concat([len, body, crc]);
}

function encodePng(size, rgba) {
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(size, 0);
  ihdr.writeUInt32BE(size, 4);
  ihdr[8] = 8;
  ihdr[9] = 6;
  const raw = Buffer.alloc((size * 4 + 1) * size);
  for (let y = 0; y < size; y += 1) {
    raw[y * (size * 4 + 1)] = 0;
    rgba.copy(raw, y * (size * 4 + 1) + 1, y * size * 4, (y + 1) * size * 4);
  }
  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk('IHDR', ihdr),
    chunk('IDAT', zlib.deflateSync(raw, { level: 9 })),
    chunk('IEND', Buffer.alloc(0)),
  ]);
}

function render(size) {
  const px = Buffer.alloc(size * size * 4);
  const scale = size / 256;
  const radius = 58 * scale;
  const set = (x, y, r, g, b, a = 255) => {
    const i = (y * size + x) * 4;
    px[i] = r; px[i + 1] = g; px[i + 2] = b; px[i + 3] = a;
  };

  // rounded dark background
  for (let y = 0; y < size; y += 1) {
    for (let x = 0; x < size; x += 1) {
      const dx = Math.max(radius - x, 0, x - (size - 1 - radius));
      const dy = Math.max(radius - y, 0, y - (size - 1 - radius));
      if (Math.hypot(dx, dy) > radius) continue;
      set(x, y, 0x14, 0x16, 0x1f);
    }
  }

  // "N": two vertical bars + a thick diagonal, colored with the gradient
  const bar = (x0, x1, y0, y1) => {
    for (let y = y0; y < y1; y += 1) {
      for (let x = x0; x < x1; x += 1) {
        if (x < 0 || y < 0 || x >= size || y >= size) continue;
        const t = ((x / size) + (y / size)) / 2;
        const r = Math.round(0x7c + (0x00 - 0x7c) * t);
        const g = Math.round(0x5c + (0xd9 - 0x5c) * t);
        const b = Math.round(0xff + (0xff - 0xff) * t);
        set(x, y, r, g, b);
      }
    }
  };
  const s = (n) => Math.round(n * scale);
  bar(s(64), s(86), s(64), s(192));
  bar(s(170), s(192), s(64), s(192));
  // diagonal from top of left bar to bottom of right bar
  const x0 = s(86), y0 = s(66), x1 = s(170), y1 = s(190), width = s(22);
  for (let y = y0; y < y1; y += 1) {
    const t = (y - y0) / (y1 - y0);
    const cx = x0 + (x1 - x0) * t;
    for (let x = Math.round(cx - width / 2); x < Math.round(cx + width / 2); x += 1) {
      if (x < 0 || y < 0 || x >= size || y >= size) continue;
      const g = ((x / size) + (y / size)) / 2;
      set(x, y,
        Math.round(0x7c + (0x00 - 0x7c) * g),
        Math.round(0x5c + (0xd9 - 0x5c) * g),
        0xff);
    }
  }
  return encodePng(size, px);
}

function encodeIco(images) {
  const header = Buffer.alloc(6);
  header.writeUInt16LE(0, 0);
  header.writeUInt16LE(1, 2);
  header.writeUInt16LE(images.length, 4);
  const entries = [];
  const bodies = [];
  let offset = 6 + 16 * images.length;
  for (const { size, data } of images) {
    const entry = Buffer.alloc(16);
    entry[0] = size >= 256 ? 0 : size;
    entry[1] = size >= 256 ? 0 : size;
    entry.writeUInt16LE(1, 4);
    entry.writeUInt16LE(32, 6);
    entry.writeUInt32LE(data.length, 8);
    entry.writeUInt32LE(offset, 12);
    offset += data.length;
    entries.push(entry);
    bodies.push(data);
  }
  return Buffer.concat([header, ...entries, ...bodies]);
}

function encodeIcns(entries) {
  const chunks = entries.map(({ type, data }) => {
    const header = Buffer.alloc(8);
    header.write(type, 0, 4, 'ascii');
    header.writeUInt32BE(data.length + 8, 4);
    return Buffer.concat([header, data]);
  });
  const body = Buffer.concat(chunks);
  const header = Buffer.alloc(8);
  header.write('icns', 0, 4, 'ascii');
  header.writeUInt32BE(body.length + 8, 4);
  return Buffer.concat([header, body]);
}

const out = __dirname;
const sizes = [32, 64, 128, 256];
const rendered = sizes.map((size) => ({ size, data: render(size) }));
for (const { size, data } of rendered) {
  const name = size === 256 ? 'org.nextgen.launcher_256.png' : `nextgen-${size}.png`;
  fs.writeFileSync(path.join(out, name), data);
}
const icon32 = rendered.find((r) => r.size === 32).data;
const icon64 = rendered.find((r) => r.size === 64).data;
const icon128 = rendered.find((r) => r.size === 128).data;
const icon256 = rendered.find((r) => r.size === 256).data;
fs.writeFileSync(path.join(out, 'nextgen.ico'), encodeIco([
  { size: 32, data: icon32 },
  { size: 64, data: icon64 },
  { size: 128, data: icon128 },
  { size: 256, data: icon256 },
]));
fs.writeFileSync(path.join(out, 'nextgen.icns'), encodeIcns([
  { type: 'ic07', data: icon128 },
  { type: 'ic08', data: icon256 },
]));
console.log('nextgen icons written');
