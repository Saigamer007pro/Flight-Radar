// Lets the browser run the radar's own code. Built by tools/build_sim.py.
#include "../src/Radar.h"
#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static Radar radar;
static Canvas canvas;
static uint8_t rgba[Canvas::W * Canvas::H * 4];
static char text[400000];

EXPORT(begin) void begin(float lat, float lon, int zoom) { radar = Radar(); radar.begin(lat, lon, zoom); }
EXPORT(textBuffer) char* textBuffer() { return text; }
EXPORT(textSize) int textSize() { return sizeof(text); }

EXPORT(flights) int flights(int n) {
  static FlightReader<Radar::MAX> f;
  f = FlightReader<Radar::MAX>();
  Json<FlightReader<Radar::MAX>> j(f);
  for (int i = 0; i < n; i++) j.push(text[i]);
  if (!f.complete) { radar.setLink(Link::NoData); return -1; }
  radar.setLink(Link::Ok);
  radar.setFlights(f.list, f.count);
  return f.count;
}
EXPORT(routeWanted) const char* routeWanted() { return radar.routeWanted(); }
EXPORT(route) void route(int n) {  // answers the question in routeWanted()
  RouteReader f;
  copyText(f.route.call, radar.routeWanted());
  Json<RouteReader> j(f);
  for (int i = 0; i < n; i++) j.push(text[i]);
  radar.setRoute(f.route);
}
EXPORT(turn) void turn(int clicks) { radar.turn(clicks); }
EXPORT(press) void press() { radar.press(); }
EXPORT(update) void update(float dt) { radar.update(dt); }
EXPORT(light) int light() { Light l = radar.light(); return l.r << 16 | l.g << 8 | l.b; }
EXPORT(count) int count() { return radar.count(); }
EXPORT(draw) uint8_t* draw() {
  radar.draw(canvas);
  for (int i = 0; i < Canvas::W * Canvas::H; i++) {
    uint32_t c = colour(canvas.px[i]);
    rgba[i * 4] = c >> 16;
    rgba[i * 4 + 1] = c >> 8;
    rgba[i * 4 + 2] = c;
    rgba[i * 4 + 3] = 255;
  }
  return rgba;
}
