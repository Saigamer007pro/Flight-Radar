#include "Radar.h"
#include <stdio.h>
#include "Map.h"

constexpr float Radar::RANGE[];
static const float PI2 = 6.2831853f, KM_LAT = 110.57f;
static const int EDGE = 112;         // pixels from the middle to the outer ring

void Radar::begin(float lat, float lon, int zoom) {
  lat_ = lat;
  lon_ = lon;
  kmLon_ = 111.32f * cosf(lat * PI2 / 360);
  zoom_ = zoom < 0 ? 0 : zoom >= ZOOMS ? ZOOMS - 1 : zoom;
  range_ = RANGE[zoom_];
  // the direction of every pixel in one quarter; the others are mirrored
  for (int y = 0; y < Canvas::C; y++)
    for (int x = 0; x < Canvas::C; x++) {
      int a = (int)(atan2f(x + .5f, y + .5f) * 1024 / PI2);
      quarter_[y][x] = (uint8_t)(a > 255 ? 255 : a);
    }
}

int Radar::index(uint32_t id) const {
  for (int i = 0; i < n_; i++)
    if (b_[i].p.id == id) return i;
  return -1;
}

void Radar::sortByDistance() {
  for (int i = 1; i < n_; i++) {
    if (distanceTo(i - 1) <= distanceTo(i)) continue;
    Blip t = b_[i];
    float d = hypotf(t.x, t.y);
    int j = i;
    for (; j > 0 && distanceTo(j - 1) > d; j--) b_[j] = b_[j - 1];
    b_[j] = t;
  }
}

void Radar::setFlights(const Plane* list, int n) {
  for (int k = 0; k < n; k++) {
    const Plane& p = list[k];
    if (p.age > LOST_S) continue;
    // the position is a little old already, so move it to where it is now
    float km = p.knots * 1.852f / 3600 * p.age, a = p.track * PI2 / 360;
    float x = (p.lon - lon_) * kmLon_ + km * sinf(a), y = (p.lat - lat_) * KM_LAT + km * cosf(a);
    int i = index(p.id);
    if (i < 0) {
      if (n_ < MAX) i = n_++;
      else {  // full: the nearest planes win
        i = 0;
        for (int j = 1; j < n_; j++)
          if (distanceTo(j) > distanceTo(i)) i = j;
        if (distanceTo(i) <= hypotf(x, y)) continue;
      }
      b_[i] = Blip();
    }
    b_[i].p = p;
    b_[i].x = x;
    b_[i].y = y;
  }
  sortByDistance();
}

void Radar::turn(int clicks) {
  if (!clicks) return;
  idle_ = 0;
  if (page_ == Page::Radar) {
    int z = zoom_ + clicks;
    zoom_ = z < 0 ? 0 : z >= ZOOMS ? ZOOMS - 1 : z;
  } else if (n_) {
    int i = index(sel_) + clicks % n_;
    sel_ = b_[(i + n_) % n_].p.id;
  }
}

void Radar::press() {
  idle_ = 0;
  if (page_ == Page::Info) {
    page_ = Page::Radar;
    return;
  }
  if (!n_) return;
  sel_ = alert_ > 0 && index(alertId_) >= 0 ? alertId_ : b_[0].p.id;
  alert_ = 0;
  page_ = Page::Info;
}

const char* Radar::routeWanted() const {
  int i = page_ == Page::Info ? index(sel_) : -1;
  return i < 0 || !strcmp(b_[i].p.call, route_.call) ? "" : b_[i].p.call;
}

void Radar::update(float dt) {
  if (dt > .5f) dt = .5f;
  t_ += dt;
  if (t_ > 1000 * PI2) t_ -= 1000 * PI2;
  idle_ += dt;
  if (alert_ > 0) alert_ -= dt;
  range_ += (RANGE[zoom_] - range_) * fminf(1, dt * 9);
  const float before = sweep_;
  sweep_ += dt / SWEEP_S;

  bool emergency = false, a380 = false, near = false;
  for (int i = 0; i < n_; i++) {
    Blip& b = b_[i];
    b.p.age += dt;
    if (b.p.age > LOST_S) {
      b_[i--] = b_[--n_];
      continue;
    }
    float km = b.p.knots * 1.852f / 3600 * dt, a = b.p.track * PI2 / 360;
    b.x += km * sinf(a);
    b.y += km * cosf(a);
    b.bright = fmaxf(.3f, b.bright - dt / (SWEEP_S * 1.4f));
    float at = atan2f(b.x, b.y) / PI2;      // 0 to 1, clockwise from north
    at -= floorf(at);
    if (at < before) at += 1;
    if (at <= sweep_) {                     // the line just went over it
      b.sx = b.x;
      b.sy = b.y;
      b.bright = 1;
      b.seen = true;
    }
    float d = hypotf(b.x, b.y);
    emergency |= b.p.emergency();
    near |= d < NEAR_KM;
    if (b.p.isA380() && d < A380_KM) {
      a380 = true;
      if (!b.announced) {
        b.announced = true;
        if (page_ == Page::Radar) {
          alert_ = 6;
          alertId_ = b.p.id;
        }
      }
    }
  }
  sweep_ -= floorf(sweep_);
  sortByDistance();
  if (page_ == Page::Info && (index(sel_) < 0 || idle_ > INFO_S)) page_ = Page::Radar;

  // the plane on top of the case: red blinks, gold pulses, green glows softly
  float pulse = .5f + .5f * sinf(t_ * 4), k = 0;
  Light c = {0, 160, 110};
  if (emergency) {
    c = {255, 0, 0};
    k = sinf(t_ * 12) > 0 ? 1 : 0;
  } else if (a380) {
    c = {255, 130, 0};
    k = .25f + .75f * pulse;
  } else if (near) {
    k = .35f + .15f * pulse;
  }
  light_ = {(uint8_t)(c.r * k), (uint8_t)(c.g * k), (uint8_t)(c.b * k)};
}

// ---------------- drawing ----------------
void Radar::backdrop(Canvas& c, bool trail) {
  const int C = Canvas::C, TRAIL = 330;
  const int s = (int)(sweep_ * 1024);
  for (int y = 0; y < Canvas::H; y++) {
    uint8_t* row = c.px + y * Canvas::W;
    int dy = y < C ? C - 1 - y : y - C;
    for (int x = 0; x < Canvas::W; x++) {
      int dx = x < C ? C - 1 - x : x - C;
      if (dx * dx + dy * dy > 119 * 119) {
        row[x] = BLACK;
        continue;
      }
      int v = 2;
      if (trail) {
        int q = quarter_[dy][dx];
        int a = y < C ? (x < C ? 1023 - q : q) : (x < C ? 512 + q : 511 - q);
        int behind = (s - a) & 1023;
        if (behind < TRAIL) v += (TRAIL - behind) * (TRAIL - behind) * 26 / (TRAIL * TRAIL);
      }
      row[x] = (uint8_t)v;
    }
  }
}

static void ring(Canvas& c, int r, int more) {
  int lx = -1, ly = -1;
  for (int i = 0, n = r * 7; i < n; i++) {
    float a = i * PI2 / n;
    int x = (int)lroundf(Canvas::C + r * cosf(a)), y = (int)lroundf(Canvas::C + r * sinf(a));
    if (x != lx || y != ly) c.glow(x, y, more);
    lx = x;
    ly = y;
  }
}

void Radar::map(Canvas& c) {
  const float k = EDGE / range_;
  const float* p = COAST;
  for (int n : COAST_LINES) {
    float px = 0, py = 0;
    for (int i = 0; i < n; i++, p += 2) {
      float x = Canvas::C + (p[1] - lon_) * kmLon_ * k, y = Canvas::C - (p[0] - lat_) * KM_LAT * k;
      if (i && fmaxf(x, px) > 0 && fminf(x, px) < Canvas::W && fmaxf(y, py) > 0 && fminf(y, py) < Canvas::H)
        Canvas::trace(px, py, x, y, [&](int a, int b) {
          int u = a - Canvas::C, v = b - Canvas::C;
          if (u * u + v * v < EDGE * EDGE) c.glow(a, b, 24);
        });
      px = x;
      py = y;
    }
  }
  for (const Airport& a : AIRPORTS) {
    float x = (a.lon - lon_) * kmLon_ * k, y = -(a.lat - lat_) * KM_LAT * k;
    if (x * x + y * y > 92 * 92) continue;
    x += Canvas::C;
    y += Canvas::C;
    float s = sinf(a.heading * PI2 / 360), o = cosf(a.heading * PI2 / 360), h = fmaxf(4, 1.8f * k);
    c.line(x - s * h, y + o * h, x + s * h, y - o * h, 2, DIM);
    if (range_ < 60) c.text(a.name, (int)x - Canvas::textWidth(a.name) / 2, (int)(y + h * fabsf(o)) + 5, DIM);
  }
}

static void planeShape(Canvas& c, float x, float y, float track, float size, uint8_t ink) {
  const float a = track * PI2 / 360, s = sinf(a) * size, o = cosf(a) * size;
  auto part = [&](float x0, float y0, float x1, float y1, int w) {  // y is forward
    c.line(x + x0 * o + y0 * s, y - y0 * o + x0 * s, x + x1 * o + y1 * s, y - y1 * o + x1 * s, w, ink);
  };
  const int wing = size > 1.2f ? 2 : 1;
  part(0, 6, 0, -5, 2);
  part(0, 2, 6, -2, wing);
  part(0, 2, -6, -2, wing);
  part(0, -4, 2.5f, -6, 1);
  part(0, -4, -2.5f, -6, 1);
}

void Radar::drawRadar(Canvas& c) {
  const int C = Canvas::C;
  backdrop(c, true);
  for (int i = 1; i <= 4; i++) ring(c, EDGE * i / 4, i == 4 ? 26 : 14);
  for (int i = 4; i < EDGE; i += 3) {
    c.glow(C - i, C, 7);
    c.glow(C + i, C, 7);
    c.glow(C, C - i, 7);
    c.glow(C, C + i, 7);
  }
  map(c);
  const float a = sweep_ * PI2;
  Canvas::trace(C, C, C + sinf(a) * EDGE, C - cosf(a) * EDGE, [&](int x, int y) { c.glow(x, y, 34); c.glow(x + 1, y, 16); });
  c.rect(C - 2, C - 2, 4, 4, WHITE);
  c.text("N", C - 2, 12, DIM);

  // Names that would cover another name or another plane are left out.
  struct Box { int x, y, w; };
  Box used[16];
  int boxes = 0;
  auto isFree = [&](int x, int y, int w) {
    for (int i = 0; i < boxes; i++)
      if (x < used[i].x + used[i].w + 3 && used[i].x < x + w + 3 && y < used[i].y + 10 && used[i].y < y + 10) return false;
    return true;
  };
  used[boxes++] = {C - 22, 204, 44};
  const float k = EDGE / range_;
  auto noPlane = [&](int me, int x, int y, int w) {
    for (int i = 0; i < n_; i++) {
      float px = C + b_[i].sx * k, py = C - b_[i].sy * k;
      if (i != me && b_[i].seen && px > x - 5 && px < x + w + 5 && py > y - 5 && py < y + 12) return false;
    }
    return true;
  };
  for (int first = 1; first >= 0; first--)      // special planes get the space first
    for (int i = 0; i < n_; i++) {
      const Blip& b = b_[i];
      const bool big = b.p.isA380(), sos = b.p.emergency();
      if (!b.seen || (big || sos) != (first == 1)) continue;
      float x = b.sx * k, y = -b.sy * k;
      if (x * x + y * y > 106 * 106) continue;
      x += C;
      y += C;
      uint8_t ink = sos ? RED : big ? GOLD : b.bright > .75f ? WHITE : b.bright > .45f ? MINT : DIM;
      planeShape(c, x, y, b.p.track, big ? 1.5f : 1, ink);
      char name[10];
      flightNumber(b.p.call, name);
      const int w = Canvas::textWidth(name), gap = big ? 14 : 11;
      for (int side = 0; side < 2 && boxes < 16; side++) {
        int tx = (int)x + (side ? -gap - w : gap), ty = (int)y - 3;
        int far = side ? tx - C : tx + w - C;
        if (far * far + (ty + 3 - C) * (ty + 3 - C) > 108 * 108 || !isFree(tx, ty, w) || !noPlane(i, tx, ty, w)) continue;
        c.text(name, tx, ty, ink);
        used[boxes++] = {tx, ty, w};
        break;
      }
    }

  char buf[24];
  snprintf(buf, sizeof(buf), "%d KM", (int)RANGE[zoom_]);
  c.rect(C - Canvas::textWidth(buf) / 2 - 4, 202, Canvas::textWidth(buf) + 8, 11, BLACK);
  c.centred(buf, 204, MINT);

  if (link_ != Link::Ok) {
    const char* m = link_ == Link::Starting ? "CONNECTING..." : link_ == Link::NoWifi ? "NO WIFI" : "NO FLIGHT DATA";
    int w = Canvas::textWidth(m, 2);
    c.rect(C - w / 2 - 6, 60, w + 12, 24, BLACK);
    c.centred(m, 65, link_ == Link::Starting ? MINT : RED, 2);
  }
  int i = alert_ > 0 ? index(alertId_) : -1;
  if (i >= 0) {
    char name[10], where[20];
    flightNumber(b_[i].p.call, name);
    snprintf(where, sizeof(where), "%d KM AWAY", (int)lroundf(distanceTo(i)));
    bool on = fmodf(alert_, .5f) < .34f;
    c.rect(38, 78, 164, 78, GOLD);
    c.rect(41, 81, 158, 72, BLACK);
    c.centred("A380!", 87, on ? GOLD : GOLD_DARK, 4);
    c.centred(name, 121, WHITE, 2);
    c.centred(where, 141, GOLD);
  }
}

static const char* compass(float x, float y) {
  static const char* W[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  float a = atan2f(x, y) / PI2;
  return W[(int)lroundf((a - floorf(a)) * 8) & 7];
}

void Radar::drawInfo(Canvas& c) {
  const int C = Canvas::C;
  backdrop(c, false);
  ring(c, EDGE, 22);
  int i = index(sel_);
  if (i < 0) return;
  const Blip& b = b_[i];
  const uint8_t ink = b.p.emergency() ? RED : b.p.isA380() ? GOLD : MINT;
  // a little plane on the rim shows which way to look
  float a = atan2f(b.x, b.y);
  planeShape(c, C + sinf(a) * 104, C - cosf(a) * 104, b.p.track, 1.3f, ink);

  char buf[48], name[10], v[12];
  flightNumber(b.p.call, name);
  c.centred(airlineName(b.p.call), 34, WHITE);
  c.centred(name, 48, ink, Canvas::fit(name, 165, 4));
  const char* type = typeName(b.p.type);
  c.centred(type, 83, WHITE, Canvas::fit(type, 175, 2));
  if (!strcmp(route_.call, b.p.call) && route_.known()) {
    snprintf(buf, sizeof(buf), "%s > %s", route_.from, route_.to);
    c.centred(buf, 106, ink, 2);
    snprintf(buf, sizeof(buf), "%.14s to %.14s", route_.fromCity, route_.toCity);
    c.centred(buf, 125, DIM);
  }
  for (int x = 45; x < 196; x += 3) c.dot(x, 140, DIM);
  auto fact = [&](int x, const char* head, const char* value, const char* unit) {
    c.text(head, x - Canvas::textWidth(head) / 2, 148, DIM);
    c.text(value, x - Canvas::textWidth(value, 2) / 2, 159, WHITE, 2);
    c.text(unit, x - Canvas::textWidth(unit) / 2, 177, DIM);
  };
  snprintf(v, sizeof(v), "%d", (int)lroundf(b.p.feet * .3048f / 10) * 10);
  fact(62, "HEIGHT", v, "M");
  snprintf(v, sizeof(v), "%d", (int)lroundf(b.p.knots * 1.852f));
  fact(C, "SPEED", v, "KM/H");
  snprintf(v, sizeof(v), "%d", (int)lroundf(distanceTo(i)));
  snprintf(buf, sizeof(buf), "KM %s", compass(b.x, b.y));
  fact(178, "AWAY", v, buf);
  if (b.p.emergency()) c.centred("EMERGENCY", 193, RED, 2);
  else {
    snprintf(buf, sizeof(buf), "%d/%d", i + 1, n_);
    c.centred(buf, 198, DIM);
  }
}

void Radar::draw(Canvas& c) {
  if (page_ == Page::Info) drawInfo(c);
  else drawRadar(c);
}
