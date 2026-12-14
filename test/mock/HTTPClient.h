#pragma once
#include "Arduino.h"
struct HTTPClient { void setTimeout(int) {} void begin(const String &) {} int GET() { return 200; } String getString() { return "1"; } void end() {} };
