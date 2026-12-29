#include "Schedule.h"

#include <stdio.h>

uint32_t secondOfWeek(int tmWday, int hour, int minute, int second) {
  const uint32_t day = static_cast<uint32_t>((tmWday + 6) % 7);
  return (day * kDay + hour * 3600u + minute * 60u + second) % kWeek;  // artık saniye için mod
}

bool decide(bool manual, bool manualOn, bool clockValid, bool scheduledOn) {
  if (manual) return manualOn;
  return clockValid && scheduledOn;
}

bool parseRule(const char* text, Rule& out) {
  char days[8] = {0};
  unsigned h, m, minutes, relay;
  int used = 0;
  if (sscanf(text, "%7[01],%2u:%2u,%4u,%2u%n", days, &h, &m, &minutes, &relay, &used) != 5) return false;
  if (text[used] != '\0' || days[6] == '\0') return false;
  if (h > 23 || m > 59 || minutes == 0 || minutes > 1440 || relay == 0) return false;

  out = Rule{static_cast<uint8_t>(relay - 1), 0, h * 3600u + m * 60u, minutes * 60u};
  for (uint8_t d = 0; d < 7; d++)
    if (days[d] == '1') out.days |= static_cast<uint8_t>(1u << d);
  return out.days != 0;
}
