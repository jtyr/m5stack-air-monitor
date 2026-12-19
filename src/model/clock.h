// Small platform abstraction so that the model and UI also build natively.
#pragma once

#include <stdint.h>
#include <time.h>

namespace clk {

// Milliseconds since boot.
uint32_t ms();

// Local wall-clock time. Returns false until the time is synced.
bool localTime(struct tm& out);

}  // namespace clk
