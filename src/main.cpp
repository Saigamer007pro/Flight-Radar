// The hardware side: screen, knob, light, Wi-Fi. What you see is in Radar.cpp.
#include <Arduino.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "Radar.h"

#if __has_include("MySettings.h")
#include "MySettings.h"
#else
#warning "Copy src/MySettings.example.h to src/MySettings.h and put your Wi-Fi in it"
#include "MySettings.example.h"
#endif

class Screen : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;

 public:
  Screen() {
    auto b = bus_.config();
    b.spi_host = VSPI_HOST;
    b.freq_write = 40000000;
    b.pin_sclk = PIN_TFT_SCLK;
    b.pin_mosi = PIN_TFT_MOSI;
    b.pin_miso = -1;
    b.pin_dc = PIN_TFT_DC;
    bus_.config(b);
    panel_.setBus(&bus_);
    auto p = panel_.config();
    p.pin_cs = PIN_TFT_CS;
    p.pin_rst = PIN_TFT_RST;
    p.pin_busy = -1;
    p.panel_width = p.memory_width = 240;
    p.panel_height = p.memory_height = 240;
    p.invert = true;
    p.readable = false;
    panel_.config(p);
    setPanel(&panel_);
  }
};

static Screen screen;
static Radar& radar = *new Radar;      // big, so they live in the larger part of the memory
static Canvas& canvas = *new Canvas;
static Preferences saved;
static uint16_t ink[INKS];

// ---------------- knob ----------------
static volatile int steps = 0;
static void IRAM_ATTR onKnob() {
  static uint8_t last = 3;
  // which way it moved, from the old and the new state of the two contacts
  static const DRAM_ATTR int8_t MOVE[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  uint8_t now = digitalRead(PIN_KNOB_CLK) << 1 | digitalRead(PIN_KNOB_DT);
  steps += MOVE[last << 2 | now];
  last = now;
}

static int knobClicks() {
  noInterrupts();
  int c = steps / KNOB_STEP;
  steps -= c * KNOB_STEP;
  interrupts();
  return c;
}

static bool knobPressed() {
  static bool was = false;
  static uint32_t changed = 0;
  bool down = digitalRead(PIN_KNOB_SW) == LOW;
  if (down == was || millis() - changed < 40) return false;
  was = down;
  changed = millis();
  return down;
}

// ---------------- internet ----------------
// This runs by itself on the other core, so the radar line never stutters.
static SemaphoreHandle_t lock;
static FlightReader<Radar::MAX>* ready = nullptr;   // guarded by lock, like everything below
static Link linkNow = Link::Starting;
static char routeAsk[9] = "";
static Route routeAnswer;
static bool routeReady = false;

struct Guard {
  Guard() { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(lock); }
};

// Gives the answer to a Json reader. Returns the HTTP code.
template <class Handler>
static int get(const char* url, Handler& handler) {
  WiFiClientSecure tls;
  tls.setInsecure();          // the data is public and nothing secret is sent
  HTTPClient http;
  http.useHTTP10(true);       // keeps the answer in one piece
  http.setTimeout(8000);
  http.setConnectTimeout(8000);
  http.setUserAgent("esp32-desk-flight-radar");
  if (!http.begin(tls, url)) return -1;
  int code = http.GET();
  if (code == 200) {
    Json<Handler> json(handler);
    WiFiClient& in = http.getStream();
    uint8_t buf[512];
    uint32_t heard = millis();
    while (millis() - heard < 5000) {
      int n = in.available();
      if (n > 0) {
        n = in.read(buf, min(n, (int)sizeof(buf)));
        for (int i = 0; i < n; i++) json.push((char)buf[i]);
        heard = millis();
      } else if (!in.connected()) break;
      else delay(2);
    }
  }
  http.end();
  return code;
}

static void setLink(Link l) {
  Guard g;
  linkNow = l;
}

static void fetchFlights() {
  static int failed = 0;
  char url[96];
  snprintf(url, sizeof(url), "https://opendata.adsb.fi/api/v3/lat/%.4f/lon/%.4f/dist/44", HOME_LAT, HOME_LON);
  auto* r = new FlightReader<Radar::MAX>();
  int code = get(url, *r);
  if (code == 200 && r->complete) {
    failed = 0;
    Guard g;
    delete ready;
    ready = r;
    linkNow = Link::Ok;
  } else {
    delete r;
    Serial.printf("no flight data, code %d\n", code);
    if (++failed >= 3) setLink(Link::NoData);
  }
}

static void fetchRoute(const char* call) {
  char url[64];
  snprintf(url, sizeof(url), "https://api.adsbdb.com/v0/callsign/%s", call);
  RouteReader r;
  get(url, r);                // a private plane has no route, that's fine
  Guard g;
  routeAnswer = r.route;
  copyText(routeAnswer.call, call);
  routeReady = true;
}

static bool plain(const char* s) {   // only letters and digits go into the address
  if (!*s) return false;
  for (; *s; s++) if (!isalnum((unsigned char)*s)) return false;
  return true;
}

static void internet(void*) {
  uint32_t next = 0, offline = millis();
  char lastAsked[9] = "";
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      if (millis() - offline > 15000) setLink(Link::NoWifi);
      delay(500);
      continue;
    }
    offline = millis();
    if ((int32_t)(millis() - next) >= 0) {
      fetchFlights();
      next = millis() + FETCH_S * 1000;
    }
    char ask[9];
    {
      Guard g;
      strcpy(ask, routeAsk);
    }
    if (strcmp(ask, lastAsked)) {
      strcpy(lastAsked, ask);
      if (plain(ask)) fetchRoute(ask);
    }
    delay(50);
  }
}

// ---------------- main loop ----------------
static void show() {
  static uint16_t line[Canvas::W * 8];
  screen.startWrite();
  screen.setAddrWindow(0, 0, Canvas::W, Canvas::H);
  for (int y = 0; y < Canvas::H; y += 8) {
    const uint8_t* p = canvas.px + y * Canvas::W;
    for (int i = 0; i < Canvas::W * 8; i++) line[i] = ink[p[i]];
    screen.writePixels(line, Canvas::W * 8, false);   // the colours are already in screen order
  }
  screen.endWrite();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_KNOB_GND, OUTPUT);
  digitalWrite(PIN_KNOB_GND, LOW);
  pinMode(PIN_KNOB_VCC, OUTPUT);
  digitalWrite(PIN_KNOB_VCC, HIGH);
  for (int p : {PIN_KNOB_CLK, PIN_KNOB_DT, PIN_KNOB_SW}) pinMode(p, INPUT_PULLUP);
  for (int p : {PIN_LED_R, PIN_LED_G, PIN_LED_B}) analogWrite(p, 0);
  delay(5);
  attachInterrupt(digitalPinToInterrupt(PIN_KNOB_CLK), onKnob, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_KNOB_DT), onKnob, CHANGE);

  for (int i = 0; i < INKS; i++) {
    uint32_t c = colour(i);
    ink[i] = __builtin_bswap16((uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F)));
  }
  screen.init();
  screen.setRotation(TFT_ROTATION);
  screen.setColorDepth(16);
  saved.begin("radar");
  radar.begin(HOME_LAT, HOME_LON, saved.getInt("zoom", 2));

  lock = xSemaphoreCreateMutex();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  xTaskCreatePinnedToCore(internet, "internet", 10240, nullptr, 1, nullptr, 0);
}

void loop() {
  static uint32_t last = millis(), zoomAt = 0;
  static int zoomSaved = radar.zoom(), zoomSeen = zoomSaved;
  uint32_t now = millis();
  float dt = (now - last) / 1000.0f;
  last = now;

  FlightReader<Radar::MAX>* fresh = nullptr;
  {
    Guard g;
    fresh = ready;
    ready = nullptr;
    radar.setLink(linkNow);
    if (routeReady) {
      radar.setRoute(routeAnswer);
      routeReady = false;
    }
    strcpy(routeAsk, radar.routeWanted());
  }
  if (fresh) {
    radar.setFlights(fresh->list, fresh->count);
    delete fresh;
  }

  radar.turn(knobClicks());
  if (knobPressed()) radar.press();
  radar.update(dt);
  radar.draw(canvas);
  show();

  Light l = radar.light();
  analogWrite(PIN_LED_R, l.r);
  analogWrite(PIN_LED_G, l.g);
  analogWrite(PIN_LED_B, l.b);

  // remember the zoom, but only once it has been left alone for a while
  if (radar.zoom() != zoomSeen) {
    zoomSeen = radar.zoom();
    zoomAt = now;
  }
  if (zoomSeen != zoomSaved && now - zoomAt > 3000) saved.putInt("zoom", zoomSaved = zoomSeen);

  uint32_t took = millis() - now;
  if (took < 33) delay(33 - took);
}
