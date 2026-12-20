// Checks for the parts that don't need hardware.
// Run:  python tools/build_sim.py --test
#include <stdio.h>
#include "../src/Radar.h"

static int failed = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) failed++;
}

static const float DT = 1 / 30.0f, LAT = 25.2532f, LON = 55.3657f;
static void run(Radar& r, float seconds) {
  for (int i = 0; i < (int)(seconds / DT); i++) r.update(DT);
}
// a plane that is this many km east and north of home
static Plane at(uint32_t id, float east, float north, const char* call = "FDB605", const char* type = "B38M") {
  Plane p;
  p.id = id;
  copyText(p.call, call);
  copyText(p.type, type);
  p.lat = LAT + north / 110.57f;
  p.lon = LON + east / (111.32f * cosf(LAT * 3.14159265f / 180));
  return p;
}
static bool number(const char* call, const char* want) {
  char out[10];
  flightNumber(call, out);
  return !strcmp(out, want);
}
static int pixels(const Canvas& c, uint8_t ink) {
  int n = 0;
  for (uint8_t p : c.px) n += p == ink;
  return n;
}

static Radar r;
static Canvas canvas;
static FlightReader<Radar::MAX> reader;

static void read(const char* s) {
  reader = FlightReader<Radar::MAX>();
  Json<FlightReader<Radar::MAX>> j(reader);
  while (*s) j.push(*s++);
}

int main() {
  {  // same layout as a real answer from adsb.fi
    read(R"({"ac":[{"hex":"8965ed","flight":"UAE380  ","r":"A6-EVN","t":"A388","alt_baro":1025,"gs":169.8,"track":302.01,"squawk":"0573",)"
         R"("nav_modes":["autopilot","approach"],"mlat":[],"lat":25.283545,"lon":55.315903,"seen_pos":0.409,"desc":"a \"big\" one, {really}"},)"
         R"({"hex":"896001","flight":"UAE131  ","t":"A388","alt_baro":"ground","lat":25.24,"lon":55.37,"seen_pos":4},)"
         R"({"hex":"896002","flight":"NOPLACE ","lastPosition":{"lat":1,"lon":2}},)"
         R"({"hex":"~89600","lat":-1.5,"lon":-2.5,"alt_baro":35000}],"msg":"No error","now":1,"total":4})");
    const Plane& p = reader.list[0];
    check(reader.complete && reader.count == 2, "reads the list, leaves out planes on the ground or without a position");
    check(p.id == 0x8965ed && !strcmp(p.call, "UAE380") && p.isA380() && fabsf(p.lat - 25.283545f) < 1e-4f && p.squawk == 573 && p.feet == 1025, "reads every detail of a plane");
    check(reader.list[1].lat == -1.5f && reader.list[1].id != 0x89600, "south, west and planes with a ~ number work");
    read(R"({"ac":[{"hex":"8965ed","lat":25.2,"lo)");
    check(!reader.complete, "notices when the connection drops halfway");
    read(R"({"ac":[],"total":0})");
    check(reader.complete && reader.count == 0, "an empty sky is fine");
  }
  {
    RouteReader rr;
    Json<RouteReader> j(rr);
    for (const char* s = R"({"response":{"flightroute":{"callsign":"UAE1","airline":{"iata":"EK","iata_code":"XX"},"origin":{"iata_code":"DXB","municipality":"Dubai","name":"Dubai International Airport"},)"
                         R"("destination":{"iata_code":"GRU","municipality":"S\u00e3o Paulo"}}}})"; *s; s++) j.push(*s);
    check(!strcmp(rr.route.from, "DXB") && !strcmp(rr.route.to, "GRU") && !strcmp(rr.route.toCity, "S?o Paulo"), "reads where a flight goes");
  }
  check(number("UAE380", "EK 380") && number("FDB1353", "FZ 1353") && number("UAE5JM", "UAE5JM") && number("A6FTT", "A6FTT") && number("", "NO NAME") && number("UAE", "UAE"), "turns radio names into flight numbers");
  check(!strcmp(airlineName("UAE5JM"), "Emirates") && !strcmp(airlineName("A6"), "") && !strcmp(typeName("B77W"), "Boeing 777") && !strcmp(typeName("ZZZZ"), "ZZZZ"), "knows airlines and plane types");
  {
    r = Radar();
    r.begin(LAT, LON);
    Plane p = at(1, 0, 0);
    p.knots = 100 / 1.852f;  // 100 km/h to the east
    p.track = 90;
    p.age = 36;              // the position is 36 seconds old: 1 km
    r.setFlights(&p, 1);
    check(fabsf(r.distanceTo(0) - 1) < .02f, "works out where an old position is by now");
    run(r, 18);
    check(fabsf(r.distanceTo(0) - 1.5f) < .03f, "planes keep moving between updates");
    run(r, 10);
    check(r.count() == 0, "forgets a plane after a minute without news");
  }
  {
    r = Radar();
    r.begin(LAT, LON, 1);
    r.draw(canvas);
    int before = pixels(canvas, WHITE) + pixels(canvas, MINT) + pixels(canvas, DIM);
    Plane p = at(1, 10, 0);   // straight to the east: the line gets there after a quarter turn
    r.setFlights(&p, 1);
    run(r, SWEEP_S * .2f);
    r.draw(canvas);
    check(pixels(canvas, WHITE) + pixels(canvas, MINT) + pixels(canvas, DIM) == before, "a plane stays hidden until the line reaches it");
    run(r, SWEEP_S * .1f);
    r.draw(canvas);
    bool there = false;
    for (int y = 115; y < 126; y++) for (int x = 170; x < 183; x++) there |= canvas.px[y * 240 + x] == WHITE;
    check(there, "then it lights up in the right place");
  }
  {
    r = Radar();
    r.begin(LAT, LON);
    r.turn(-9);
    check(r.zoom() == 0, "zooming in stops at 10 km");
    r.turn(20);
    check(r.zoom() == Radar::ZOOMS - 1, "zooming out stops at 80 km");
    r.press();
    check(r.page() == Page::Radar, "nothing to show without planes");
    Plane p[3] = {at(1, 30, 0, "QTR826"), at(2, 0, 8, "ABY113"), at(3, -20, 0, "SBI5785")};
    r.setFlights(p, 3);
    r.press();
    check(r.page() == Page::Info && r.plane(r.selected()).id == 2, "pressing the knob shows the nearest plane");
    check(!strcmp(r.routeWanted(), "ABY113"), "and asks where it goes");
    Route route;
    copyText(route.call, "ABY113");
    r.setRoute(route);
    check(!*r.routeWanted(), "but only once, even if nobody knows");
    r.turn(1);
    bool ok = r.plane(r.selected()).id == 3;
    r.turn(2);
    ok &= r.plane(r.selected()).id == 2;
    r.turn(-1);
    ok &= r.plane(r.selected()).id == 1;
    r.turn(-7);
    ok &= r.selected() >= 0;
    check(ok, "turning it goes round all the planes");
    r.press();
    check(r.page() == Page::Radar, "pressing again goes back");
    r.press();
    for (int i = 0; i < 6; i++) { run(r, 10); for (Plane& q : p) q.age = 0; r.setFlights(p, 3); }
    check(r.page() == Page::Radar, "goes back by itself after a while");
  }
  {
    r = Radar();
    r.begin(LAT, LON);
    Plane p = at(7, 30, 0, "UAE362", "A388");
    r.setFlights(&p, 1);
    run(r, 1);
    check(!r.alerting() && r.light().r == 0 && r.light().g == 0, "an A380 far away does nothing");
    p = at(7, 9, 0, "UAE362", "A388");
    r.setFlights(&p, 1);
    run(r, 1);
    r.draw(canvas);
    check(r.alerting() && r.light().r > r.light().g && r.light().b == 0 && pixels(canvas, GOLD) > 900, "an A380 close by sets off the alert and the gold light");
    run(r, 8);
    r.setFlights(&p, 1);
    run(r, 1);
    check(!r.alerting() && r.light().r > 0, "the alert comes once, the light stays while it's close");
    p = at(7, 30, 0, "UAE362", "A388");
    r.setFlights(&p, 1);
    run(r, 1);
    check(r.light().r == 0, "and goes out when it leaves");
    Plane q = at(8, 3, 0);
    r.setFlights(&q, 1);
    run(r, 1);
    check(r.light().g > 0 && r.light().r == 0, "any plane right above makes it glow green");
    q.squawk = 7700;
    r.setFlights(&q, 1);
    bool on = false, off = false;
    for (int i = 0; i < 60; i++) { r.update(DT); on |= r.light().r == 255; off |= r.light().r == 0; }
    check(on && off, "an emergency blinks red");
  }
  {  // a long time with nonsense: never crash, never draw outside the circle
    r = Radar();
    r.begin(LAT, LON);
    uint32_t s = 1;
    auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) / 8388608.0f - 1; };
    bool good = true;
    static Plane p[100];
    for (int i = 0; i < 20000; i++) {
      if (i % 300 == 0) {
        int n = (int)(50 + 50 * rnd());
        for (int k = 0; k < n; k++) {
          p[k] = at(1 + (int)(400 + 399 * rnd()), 90 * rnd(), 90 * rnd(), k % 9 ? "UAE88888" : "", k % 5 ? "B77W" : "A388");
          p[k].track = 180 + 180 * rnd();
          p[k].knots = 300 + 300 * rnd();
          p[k].squawk = k % 40 ? 1200 : 7600;
        }
        r.setFlights(p, n);
      }
      if (i % 37 == 0) r.turn((int)(4 * rnd()));
      if (i % 101 == 0) r.press();
      r.setLink((Link)(i / 50 % 4));
      r.update(i % 400 == 0 ? 3 : DT);
      if (i % 40 == 0) {
        r.draw(canvas);
        for (int y = 0; y < 240; y++)
          for (int x = 0; x < 240; x++)
            if ((x - 119.5f) * (x - 119.5f) + (y - 119.5f) * (y - 119.5f) > 121.f * 121) good &= canvas.px[y * 240 + x] == BLACK;
        for (uint8_t v : canvas.px) good &= v < INKS;
      }
      good &= r.count() <= Radar::MAX;
      for (int k = 1; k < r.count(); k++) good &= r.distanceTo(k - 1) <= r.distanceTo(k);
    }
    check(good, "ten minutes of nonsense planes never breaks the picture");
  }
  if (failed) printf("%d FAILED\n", failed);
  else printf("all passed\n");
  return failed;
}
