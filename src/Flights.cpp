#include "Flights.h"
#include <ctype.h>
#include <stdio.h>

struct Airline { const char *icao, *iata, *name; };
static const Airline AIRLINES[] = {
  {"UAE", "EK", "Emirates"}, {"FDB", "FZ", "flydubai"}, {"ABY", "G9", "Air Arabia"}, {"ETD", "EY", "Etihad"},
  {"QTR", "QR", "Qatar Airways"}, {"SVA", "SV", "Saudia"}, {"GFA", "GF", "Gulf Air"}, {"KAC", "KU", "Kuwait Airways"},
  {"OMA", "WY", "Oman Air"}, {"KNE", "XY", "flynas"}, {"FAD", "F3", "flyadeal"}, {"JZR", "J9", "Jazeera"},
  {"AXB", "IX", "Air India Express"}, {"AIC", "AI", "Air India"}, {"IGO", "6E", "IndiGo"}, {"SEJ", "SG", "SpiceJet"},
  {"PIA", "PK", "Pakistan Intl"}, {"ALK", "UL", "SriLankan"}, {"BBC", "BG", "Biman"}, {"MSR", "MS", "EgyptAir"},
  {"RJA", "RJ", "Royal Jordanian"}, {"MEA", "ME", "Middle East Airlines"}, {"IAW", "IA", "Iraqi Airways"}, {"IRA", "IR", "Iran Air"},
  {"ETH", "ET", "Ethiopian"}, {"KQA", "KQ", "Kenya Airways"}, {"THY", "TK", "Turkish Airlines"}, {"PGT", "PC", "Pegasus"},
  {"BAW", "BA", "British Airways"}, {"VIR", "VS", "Virgin Atlantic"}, {"DLH", "LH", "Lufthansa"}, {"AFR", "AF", "Air France"},
  {"KLM", "KL", "KLM"}, {"SWR", "LX", "SWISS"}, {"WZZ", "W6", "Wizz Air"}, {"AFL", "SU", "Aeroflot"}, {"SBI", "S7", "S7 Airlines"},
  {"SIA", "SQ", "Singapore Airlines"}, {"THA", "TG", "Thai Airways"}, {"CPA", "CX", "Cathay Pacific"}, {"CCA", "CA", "Air China"},
  {"CES", "MU", "China Eastern"}, {"CSN", "CZ", "China Southern"}, {"QFA", "QF", "Qantas"}, {"FDX", "FX", "FedEx"}, {"UPS", "5X", "UPS"},
};
static const struct { const char *icao, *name; } TYPES[] = {
  {"A388", "Airbus A380"}, {"A359", "Airbus A350"}, {"A35K", "Airbus A350"}, {"A332", "Airbus A330"}, {"A333", "Airbus A330"},
  {"A339", "Airbus A330neo"}, {"A318", "Airbus A318"}, {"A319", "Airbus A319"}, {"A320", "Airbus A320"}, {"A20N", "Airbus A320neo"},
  {"A321", "Airbus A321"}, {"A21N", "Airbus A321neo"}, {"BCS3", "Airbus A220"}, {"B737", "Boeing 737"}, {"B738", "Boeing 737"},
  {"B739", "Boeing 737"}, {"B38M", "Boeing 737 MAX"}, {"B39M", "Boeing 737 MAX"}, {"B744", "Boeing 747"}, {"B748", "Boeing 747"},
  {"B752", "Boeing 757"}, {"B763", "Boeing 767"}, {"B772", "Boeing 777"}, {"B77L", "Boeing 777"}, {"B77W", "Boeing 777"},
  {"B788", "Boeing 787"}, {"B789", "Boeing 787"}, {"B78X", "Boeing 787"}, {"E190", "Embraer 190"}, {"E195", "Embraer 195"},
  {"AT76", "ATR 72"}, {"C172", "Cessna 172"}, {"EC30", "Helicopter"}, {"EC35", "Helicopter"}, {"A139", "Helicopter"}, {"B06", "Helicopter"},
};

static const Airline* find(const char* call) {
  if (strlen(call) < 4 || !isdigit((unsigned char)call[3])) return nullptr;
  for (const Airline& a : AIRLINES)
    if (!strncmp(call, a.icao, 3)) return &a;
  return nullptr;
}
const char* airlineName(const char* call) {
  const Airline* a = find(call);
  return a ? a->name : "";
}
void flightNumber(const char* call, char (&out)[10]) {
  const Airline* a = find(call);
  // a name with letters in it, like UAE5JM, isn't the number on your ticket
  bool digits = a && strspn(call + 3, "0123456789") == strlen(call + 3);
  if (digits) snprintf(out, sizeof(out), "%s %.6s", a->iata, call + 3);
  else snprintf(out, sizeof(out), "%s", call[0] ? call : "NO NAME");
}
const char* typeName(const char* type) {
  for (auto& t : TYPES)
    if (!strcmp(type, t.icao)) return t.name;
  return type;
}
