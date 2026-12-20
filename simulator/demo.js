// Made-up flights for the simulator and the README pictures, in the same
// format as the real ones.
let home = { lat: 25.2532, lon: 55.3657 };   // Dubai airport
const DEMO = [  // call, type, km east, km north, direction, knots, feet, from, to
  ['UAE203', 'A388', 31, -19, 301, 190, 5200, 'JFK New York', 'DXB Dubai'], ['FDB1335', 'B38M', -6, 9, 20, 250, 6500, 'DXB Dubai', 'TBS Tbilisi'],
  ['UAE77', 'B77W', -14, 4, 283, 320, 11200, 'DXB Dubai', 'CDG Paris'], ['ABY113', 'A320', 22, 14, 120, 210, 4100, 'SHJ Sharjah', 'BOM Mumbai'],
  ['ETD41', 'B789', -38, -35, 40, 410, 24000, 'AUH Abu Dhabi', 'MXP Milan'], ['QTR826', 'A359', 5, -27, 79, 470, 37000, 'DOH Doha', 'BKK Bangkok'],
  ['AXB389', 'B38M', 12, -7, 301, 145, 1800, 'CCJ Kozhikode', 'DXB Dubai'], ['THY760', 'B77W', -24, 26, 135, 330, 12800, 'IST Istanbul', 'DXB Dubai'],
  ['A6FTT', 'EC30', -9, -11, 45, 110, 900], ['SIA494', 'A359', 44, 30, 250, 460, 35000, 'SIN Singapore', 'DXB Dubai'],
  ['BAW107', 'B77W', -52, 48, 128, 440, 28000, 'LHR London', 'DXB Dubai'], ['UAE5JM', 'B77W', -3, 18, 350, 290, 9800, 'DXB Dubai', 'HAM Hamburg'],
].map(([call, type, x, y, track, gs, alt, from, to], i) => ({ call, type, x, y, track, gs, alt, from, to, id: 0x896100 + i }));
function moveDemo(dt) {
  for (const p of DEMO) {
    const km = p.gs * 1.852 / 3600 * dt, a = p.track * Math.PI / 180;
    p.x += km * Math.sin(a); p.y += km * Math.cos(a);
    if (Math.hypot(p.x, p.y) > 75) { p.x = -p.x * .95; p.y = -p.y * .95; }   // comes back in on the other side
  }
}
const demoList = () => JSON.stringify({ ac: DEMO.map(p => ({ hex: p.id.toString(16), flight: p.call.padEnd(8), t: p.type, alt_baro: p.alt, gs: p.gs, track: p.track, squawk: '1200', nav_modes: ['autopilot'],
  lat: home.lat + p.y / 110.57, lon: home.lon + p.x / (111.32 * Math.cos(home.lat * Math.PI / 180)), seen_pos: 0 })), msg: 'No error' });
function demoRoute(call) {
  const p = DEMO.find(p => p.call === call), port = s => ({ iata_code: s.slice(0, 3), municipality: s.slice(4) });
  return JSON.stringify({ response: p && p.from ? { flightroute: { origin: port(p.from), destination: port(p.to) } } : 'unknown callsign' });
}
function sendA380(n) {
  DEMO.push({ call: 'UAE' + n, type: 'A388', x: -6, y: 5, track: 120, gs: 180, alt: 2400, from: 'LHR London', to: 'DXB Dubai', id: 0x8965ed + n });
}
