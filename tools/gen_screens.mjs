// Draws the screen pictures in docs/images with the radar's real code.
// Run:  node tools/gen_screens.mjs            the pictures
//       node tools/gen_screens.mjs frames/    also the frames for the moving one
import { mkdirSync, readFileSync, writeFileSync } from 'fs';
import { deflateSync, crc32 } from 'zlib';

const root = new URL('..', import.meta.url);
const file = p => readFileSync(new URL(p, root), 'utf8');
const { RADAR_WASM, DEMO, moveDemo, demoList, demoRoute, sendA380, home } =
  new Function(file('simulator/radar.js') + file('simulator/demo.js') + 'return { RADAR_WASM, DEMO, moveDemo, demoList, demoRoute, sendA380, home };')();
const none = new Proxy({}, { get: () => () => 0 });
const { instance } = await WebAssembly.instantiate(Buffer.from(RADAR_WASM, 'base64'), { wasi_snapshot_preview1: none });
const sim = instance.exports;
sim._initialize?.();

const give = s => { const b = Buffer.from(s); new Uint8Array(sim.memory.buffer, sim.textBuffer(), b.length).set(b); return b.length; };
const wanted = () => { const m = new Uint8Array(sim.memory.buffer); let p = sim.routeWanted(), s = ''; while (m[p]) s += String.fromCharCode(m[p++]); return s; };
let since = 99;
function run(seconds) {
  for (let i = 0; i < Math.round(seconds * 30); i++) {
    if ((since += 1 / 30) > 10) { sim.flights(give(demoList())); since = 0; }
    moveDemo(1 / 30);
    sim.update(1 / 30);
    if (wanted()) sim.route(give(demoRoute(wanted())));
  }
}
function png(path, size = 480) {
  const px = new Uint8Array(sim.memory.buffer, sim.draw(), 240 * 240 * 4), rows = [];
  for (let y = 0; y < size; y++) {
    const row = Buffer.alloc(1 + size * 4);
    for (let x = 0; x < size; x++) {
      const i = ((y * 240 / size | 0) * 240 + (x * 240 / size | 0)) * 4;
      const edge = size / 2 - Math.hypot(x + .5 - size / 2, y + .5 - size / 2);
      row.set([px[i], px[i + 1], px[i + 2], Math.max(0, Math.min(255, edge * 255))], 1 + x * 4);
    }
    rows.push(row);
  }
  const chunk = (type, data) => {
    const body = Buffer.concat([Buffer.from(type), data]), out = Buffer.alloc(body.length + 8);
    out.writeUInt32BE(data.length); body.copy(out, 4); out.writeUInt32BE(crc32(body), body.length + 4);
    return out;
  };
  const head = Buffer.alloc(13);
  head.writeUInt32BE(size); head.writeUInt32BE(size, 4); head.set([8, 6], 8);
  writeFileSync(path, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', deflateSync(Buffer.concat(rows))), chunk('IEND', Buffer.alloc(0))]));
}
const shot = name => png(new URL(`docs/images/screen-${name}.png`, root));

sim.begin(home.lat, home.lon, 2);
run(13.4);
shot('radar');
if (process.argv[2]) {       // one full turn of the line: 60 pictures, 15 a second
  mkdirSync(process.argv[2], { recursive: true });
  for (let i = 0; i < 60; i++) { png(`${process.argv[2]}/${String(i).padStart(2, '0')}.png`, 240); run(1 / 15); }
}
sim.turn(-1);
run(8.2);
shot('close');
sim.turn(2);
run(8.2);
shot('far');
sim.turn(-1);
sim.press();
run(.5);
shot('info');
sim.press();
sendA380(380);
since = 99;
run(1.3);
shot('a380');
run(6);
sim.press();
run(.5);
shot('a380-info');
console.log('screens written');
