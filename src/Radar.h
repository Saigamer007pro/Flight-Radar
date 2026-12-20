// Everything the gadget shows and does, without any hardware in it. The same
// code runs on the ESP32, in the browser simulator and in the tests.
#pragma once
#include "Canvas.h"
#include "Flights.h"
#include "config.h"

enum class Link : uint8_t { Starting, NoWifi, NoData, Ok };
enum class Page : uint8_t { Radar, Info };
struct Light { uint8_t r, g, b; };

class Radar {
 public:
  static constexpr int MAX = 64, ZOOMS = 4;
  static constexpr float RANGE[ZOOMS] = {10, 20, 40, 80};  // km

  void begin(float lat, float lon, int zoom = 2);
  void setFlights(const Plane* list, int n);
  void setRoute(const Route& r) { route_ = r; }
  void setLink(Link l) { link_ = l; }

  void turn(int clicks);     // on the radar: zoom. On the info page: next plane
  void press();              // opens and closes the info page
  void update(float dt);
  void draw(Canvas& c);

  Light light() const { return light_; }
  Page page() const { return page_; }
  int zoom() const { return zoom_; }
  int count() const { return n_; }
  bool alerting() const { return alert_ > 0; }
  // The plane whose route we'd like to know, or "" if there's nothing to ask.
  const char* routeWanted() const;
  float distanceTo(int i) const { return hypotf(b_[i].x, b_[i].y); }
  const Plane& plane(int i) const { return b_[i].p; }
  int selected() const { return index(sel_); }

 private:
  struct Blip {
    Plane p;
    float x = 0, y = 0;      // km east and north of home, right now
    float sx = 0, sy = 0;    // where the radar line last saw it
    float bright = 0;        // 1 just after the line passed
    bool seen = false, announced = false;
  };
  Blip b_[MAX];
  int n_ = 0, zoom_ = 2;
  float lat_ = 0, lon_ = 0, kmLon_ = 100;
  float range_ = 40, sweep_ = 0, t_ = 0, alert_ = 0, idle_ = 0;
  uint32_t sel_ = 0, alertId_ = 0;
  Page page_ = Page::Radar;
  Link link_ = Link::Starting;
  Light light_ = {0, 0, 0};
  Route route_;
  uint8_t quarter_[Canvas::C][Canvas::C];

  int index(uint32_t id) const;
  void sortByDistance();
  void drawRadar(Canvas& c);
  void drawInfo(Canvas& c);
  void backdrop(Canvas& c, bool trail);
  void map(Canvas& c);
};
