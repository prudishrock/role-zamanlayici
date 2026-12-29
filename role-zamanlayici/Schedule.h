#pragma once
#include <stddef.h>
#include <stdint.h>

// Haftalık röle planı. Arduino'ya bağlı değildir, bilgisayarda test edilir.
//
// Zaman "haftanın saniyesi" olarak tutulur: Pazartesi 00:00:00 = 0.
// Bu sayede gece yarısını veya pazarı pazartesiye bağlayan geceyi aşan
// kurallar için ayrı bir koşul gerekmez, hepsi tek bir mod işlemidir.

const uint32_t kDay = 86400;
const uint32_t kWeek = 7 * kDay;
const uint32_t kNever = 0xFFFFFFFFu;

struct Rule {
  uint8_t relay;
  uint8_t days;       // bit 0 = Pazartesi ... bit 6 = Pazar (başlangıç günü)
  uint32_t startSec;  // günün saniyesi
  uint32_t duration;  // saniye, en fazla 24 saat
};

uint32_t secondOfWeek(int tmWday, int hour, int minute, int second);  // tmWday: 0 = Pazar

template <size_t Relays, size_t MaxRules>
class Schedule {
 public:
  bool add(const Rule& r) {
    if (count_ == MaxRules || !valid(r)) return false;
    rules_[count_++] = r;
    return true;
  }
  bool remove(size_t i) {
    if (i >= count_) return false;
    for (; i + 1 < count_; i++) rules_[i] = rules_[i + 1];
    count_--;
    return true;
  }
  void clear() { count_ = 0; }
  size_t size() const { return count_; }
  const Rule& operator[](size_t i) const { return rules_[i]; }

  static bool valid(const Rule& r) {
    return r.relay < Relays && (r.days & 0x7F) && !(r.days & 0x80) && r.startSec < kDay &&
           r.duration > 0 && r.duration <= kDay;
  }

  bool isOn(uint8_t relay, uint32_t now) const {
    for (size_t i = 0; i < count_; i++)
      if (rules_[i].relay == relay && remaining(rules_[i], now) > 0) return true;
    return false;
  }

  // Rölenin durumunun değişeceği ana kalan saniye. Hiç değişmeyecekse kNever.
  uint32_t nextChange(uint8_t relay, uint32_t now) const {
    const bool state = isOn(relay, now);
    uint32_t best = kNever;
    for (size_t i = 0; i < count_; i++) {
      const Rule& r = rules_[i];
      if (r.relay != relay) continue;
      for (uint8_t d = 0; d < 7; d++) {
        if (!(r.days & (1u << d))) continue;
        const uint32_t start = d * kDay + r.startSec;
        const uint32_t edges[2] = {start % kWeek, (start + r.duration) % kWeek};
        for (uint32_t e : edges) {
          uint32_t wait = (e + kWeek - now) % kWeek;
          if (wait == 0) wait = kWeek;
          // Çakışan başka bir kural durumu koruyorsa bu sınır değişim sayılmaz.
          if (wait < best && isOn(relay, (now + wait) % kWeek) != state) best = wait;
        }
      }
    }
    return best;
  }

 private:
  // Kural şu an etkinse kalan süre, değilse 0.
  static uint32_t remaining(const Rule& r, uint32_t now) {
    uint32_t best = 0;
    for (uint8_t d = 0; d < 7; d++) {
      if (!(r.days & (1u << d))) continue;
      const uint32_t elapsed = (now + kWeek - (d * kDay + r.startSec)) % kWeek;
      if (elapsed < r.duration && r.duration - elapsed > best) best = r.duration - elapsed;
    }
    return best;
  }

  Rule rules_[MaxRules];
  size_t count_ = 0;
};

// Elle kontrol. Süresi dolunca röle kendiliğinden plana döner,
// böylece açık unutulan bir röle sonsuza kadar açık kalmaz.
class Override {
 public:
  void set(bool on, uint32_t nowMs, uint32_t durationMs) {
    active_ = true;
    on_ = on;
    since_ = nowMs;
    duration_ = durationMs;
  }
  void clear() { active_ = false; }
  bool active(uint32_t nowMs) {
    if (active_ && nowMs - since_ >= duration_) active_ = false;
    return active_;
  }
  bool on() const { return on_; }

 private:
  bool active_ = false, on_ = false;
  uint32_t since_ = 0, duration_ = 0;
};

// Saat bilinmiyorsa plan çalışmaz ve röle kapalı kalır. Elle kontrol yine çalışır.
bool decide(bool manual, bool manualOn, bool clockValid, bool scheduledOn);

// "gun,saat:dakika,sure_dk,role" biçimini okur. Örnek: "1111100,08:30,45,1"
// Günler Pazartesi'den başlar, röle numarası 1'den başlar.
bool parseRule(const char* text, Rule& out);
