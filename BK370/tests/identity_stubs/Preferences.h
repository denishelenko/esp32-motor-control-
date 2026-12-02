#pragma once
#include "Arduino.h"
struct Preferences { static inline String stored; bool begin(const char*,bool){return true;} String getString(const char*,const char* fallback){return stored.empty()?String(fallback):stored;} size_t putString(const char*, const String& s){stored=s;return s.size();} void end(){} };
