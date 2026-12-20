// What the radar knows about a plane, and how to read it from the internet.
#pragma once
#include <stdlib.h>
#include "Json.h"

struct Plane {
  uint32_t id = 0;          // every plane has its own number
  char call[9] = "";        // what it's called on the radio, like UAE380
  char type[5] = "";        // like A388
  float lat = 0, lon = 0;
  float track = 0;          // direction it flies, degrees from north
  float knots = 0;
  float feet = 0;
  float age = 0;            // how old the position is, in seconds
  int squawk = 0;
  bool ground = false;
  bool isA380() const { return !strcmp(type, "A388"); }
  bool emergency() const { return squawk == 7500 || squawk == 7600 || squawk == 7700; }
};

struct Route {
  char call[9] = "";
  char from[4] = "", to[4] = "";
  char fromCity[24] = "", toCity[24] = "";
  bool known() const { return from[0] && to[0]; }
};

template <int N>
static void copyText(char (&to)[N], const char* from) {
  int n = 0;
  for (; n < N - 1 && from[n]; n++) to[n] = from[n];
  while (n && to[n - 1] == ' ') n--;
  to[n] = 0;
}

// Reads the list from adsb.fi and keeps the planes that are in the air.
template <int MAX>
class FlightReader {
  Plane p_;
  bool pos_ = false;

 public:
  Plane list[MAX];
  int count = 0;
  bool complete = false;    // stays false if the connection dropped halfway

  void value(int depth, const char*, const char* key, const char* v) {
    if (depth != 3) return;
    auto is = [&](const char* k) { return !strcmp(key, k); };
    if (is("hex")) p_.id = strtoul(*v == '~' ? v + 1 : v, nullptr, 16) | (*v == '~' ? 1u << 24 : 0);
    else if (is("flight")) copyText(p_.call, v);
    else if (is("t")) copyText(p_.type, v);
    else if (is("lat")) { p_.lat = strtof(v, nullptr); pos_ = true; }
    else if (is("lon")) p_.lon = strtof(v, nullptr);
    else if (is("track")) p_.track = strtof(v, nullptr);
    else if (is("gs")) p_.knots = strtof(v, nullptr);
    else if (is("seen_pos")) p_.age = strtof(v, nullptr);
    else if (is("squawk")) p_.squawk = atoi(v);
    else if (is("alt_baro")) { p_.ground = !strcmp(v, "ground"); p_.feet = strtof(v, nullptr); }
  }
  void objectEnd(int depth) {
    if (depth == 1) complete = true;
    if (depth != 3) return;
    if (pos_ && p_.id && !p_.ground && count < MAX) list[count++] = p_;
    p_ = Plane();
    pos_ = false;
  }
};

// Reads where a flight goes from adsbdb.com.
struct RouteReader {
  Route route;
  void value(int, const char* parent, const char* key, const char* v) {
    bool from = !strcmp(parent, "origin"), to = !strcmp(parent, "destination");
    if (!from && !to) return;
    if (!strcmp(key, "iata_code")) { if (from) copyText(route.from, v); else copyText(route.to, v); }
    if (!strcmp(key, "municipality")) { if (from) copyText(route.fromCity, v); else copyText(route.toCity, v); }
  }
  void objectEnd(int) {}
};

// UAE380 gives "EK 380" and "Emirates". Anything it doesn't know stays as it is.
const char* airlineName(const char* call);
void flightNumber(const char* call, char (&out)[10]);
const char* typeName(const char* type);
