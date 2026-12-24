// The JSON reader, set up the same way for lessons and for the classroom server.
#pragma once
#include <stdexcept>
#define PICOJSON_USE_RVALUE_REFERENCE 0
#define PICOJSON_ASSERT(x) do {if(!(x)) throw std::runtime_error("Invalid JSON response.");} while(0)
#include "../include/picojson.h"
