#include <cstdio>

#include "../role-zamanlayici/Schedule.h"

static int failures = 0, checks = 0;
#define CHECK(x) \
  do { checks++; if (!(x)) { failures++; std::printf("  HATA satir %d: %s\n", __LINE__, #x); } } while (0)

typedef Schedule<4, 8> Plan;
static uint32_t at(int day, int h, int m = 0, int s = 0) { return day * kDay + h * 3600u + m * 60u + s; }
enum { PZT, SAL, CAR, PER, CUM, CMT, PAZ };
static uint8_t bit(int d) { return static_cast<uint8_t>(1u << d); }

static void hafta_pazartesi_baslar() {
  CHECK(secondOfWeek(1, 0, 0, 0) == 0);
  CHECK(secondOfWeek(0, 23, 59, 59) == kWeek - 1);
  CHECK(secondOfWeek(0, 23, 59, 60) == 0);
}
static void sinirlar_dogru() {
  Plan p;
  CHECK(p.add({0, bit(PZT), 9 * 3600, 600}));
  CHECK(!p.isOn(0, at(PZT, 8, 59, 59)));
  CHECK(p.isOn(0, at(PZT, 9)));
  CHECK(p.isOn(0, at(PZT, 9, 9, 59)));
  CHECK(!p.isOn(0, at(PZT, 9, 10)));
  CHECK(!p.isOn(0, at(SAL, 9)));
  CHECK(!p.isOn(1, at(PZT, 9)));
}
static void gece_yarisini_asan_kural_baslangic_gunune_baglidir() {
  Plan p;
  p.add({0, bit(CUM), 23 * 3600, 2 * 3600});
  CHECK(p.isOn(0, at(CUM, 23, 30)));
  CHECK(p.isOn(0, at(CMT, 0, 30)));
  CHECK(!p.isOn(0, at(CMT, 1)));
  CHECK(!p.isOn(0, at(CUM, 0, 30)));
}
static void pazar_gecesi_pazartesiye_tasar() {
  Plan p;
  p.add({0, bit(PAZ), 23 * 3600, 2 * 3600});
  CHECK(p.isOn(0, at(PAZ, 23, 59, 59)));
  CHECK(p.isOn(0, at(PZT, 0)));
  CHECK(!p.isOn(0, at(PZT, 1)));
}
static void yirmi_dort_saat_her_gun_hep_acik() {
  Plan p;
  p.add({0, 0x7F, 5 * 3600, kDay});
  bool all = true;
  for (uint32_t t = 0; t < kWeek; t += 599) all = all && p.isOn(0, t);
  CHECK(all);
  CHECK(p.nextChange(0, 0) == kNever);
}
static void sonraki_degisim_cakismayi_atlar() {
  Plan p;
  p.add({0, bit(PZT), 9 * 3600, 3600});
  p.add({0, bit(PZT), 9 * 3600 + 1800, 3600});  // 09:30 - 10:30
  CHECK(p.nextChange(0, at(PZT, 8)) == 3600);
  CHECK(p.nextChange(0, at(PZT, 9)) == 5400);
  CHECK(p.nextChange(0, at(PZT, 10, 30)) == kWeek - 5400);
  CHECK(p.nextChange(1, 0) == kNever);
}
static void sonraki_degisim_kaba_kuvvetle_ayni() {
  Plan p;
  p.add({0, 0x41, 23 * 3600, 7200});  // Pzt + Paz
  p.add({0, bit(CAR), 0, 60});
  p.add({0, bit(PZT), 0, 5400});
  for (uint32_t t = 0; t < kWeek; t += 7177) {
    uint32_t k = 1;
    while (k <= kWeek && p.isOn(0, (t + k) % kWeek) == p.isOn(0, t)) k++;
    CHECK(p.nextChange(0, t) == k);
  }
}
static void gecersiz_kural_reddedilir() {
  Plan p;
  CHECK(!p.add({4, 1, 0, 60}));
  CHECK(!p.add({0, 0, 0, 60}));
  CHECK(!p.add({0, 0x80, 0, 60}));
  CHECK(!p.add({0, 1, kDay, 60}));
  CHECK(!p.add({0, 1, 0, 0}));
  CHECK(!p.add({0, 1, 0, kDay + 1}));
  for (int i = 0; i < 8; i++) CHECK(p.add({0, 1, 0, 60}));
  CHECK(!p.add({0, 1, 0, 60}));
}
static void silince_sira_korunur() {
  Plan p;
  for (uint8_t i = 0; i < 3; i++) p.add({i, 1, 0, 60});
  CHECK(p.remove(1));
  CHECK(p.size() == 2 && p[0].relay == 0 && p[1].relay == 2);
  CHECK(!p.remove(2));
}
static void metin_okunur() {
  Rule r;
  CHECK(parseRule("1111100,08:30,45,1", r));
  CHECK(r.days == 0x1F && r.startSec == 30600 && r.duration == 2700 && r.relay == 0);
  const char* bad[] = {"", "1111100", "111110,08:30,45,1", "0000000,08:30,45,1", "1111100,24:00,45,1",
                       "1111100,08:60,45,1", "1111100,08:30,0,1", "1111100,08:30,1441,1",
                       "1111100,08:30,45,0", "1111100,08:30,45,1x", "1111100,08:30,45,1,2"};
  for (const char* b : bad) CHECK(!parseRule(b, r));
}
static void elle_komut_suresi_dolunca_biter() {
  Override o;
  CHECK(!o.active(0));
  o.set(true, 0xFFFFFF00u, 1000);  // millis() sayacı süre içinde sıfırlanıyor
  CHECK(o.active(0xFFFFFFFFu) && o.on());
  CHECK(o.active(700));
  CHECK(!o.active(744));
  CHECK(!o.active(0xFFFFFF10u));  // süresi dolan komut geri gelmez
}
static void saat_yoksa_plan_calismaz() {
  CHECK(!decide(false, false, false, true));
  CHECK(decide(false, false, true, true));
  CHECK(decide(true, true, false, false));
  CHECK(!decide(true, false, true, true));
}

int main() {
#define RUN(t) do { int b = failures; t(); std::printf("%s  %s\n", failures == b ? "GECTI" : "KALDI", #t); } while (0)
  RUN(hafta_pazartesi_baslar);
  RUN(sinirlar_dogru);
  RUN(gece_yarisini_asan_kural_baslangic_gunune_baglidir);
  RUN(pazar_gecesi_pazartesiye_tasar);
  RUN(yirmi_dort_saat_her_gun_hep_acik);
  RUN(sonraki_degisim_cakismayi_atlar);
  RUN(sonraki_degisim_kaba_kuvvetle_ayni);
  RUN(gecersiz_kural_reddedilir);
  RUN(silince_sira_korunur);
  RUN(metin_okunur);
  RUN(elle_komut_suresi_dolunca_biter);
  RUN(saat_yoksa_plan_calismaz);
  std::printf("%d kontrol, %d hata\n", checks, failures);
  return failures ? 1 : 0;
}
