// Röle Zamanlayıcı: haftalık plana ve elle komuta göre röle sürer.
#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>

#include "Schedule.h"
#include "config.h"
#include "page.h"

static const uint32_t OVERRIDE_MS = 30UL * 60UL * 1000UL;  // elle komut 30 dk geçerli

typedef Schedule<RELAY_COUNT, MAX_RULES> Plan;
static Plan plan;
static Override overrides[RELAY_COUNT];
static bool relayOn[RELAY_COUNT];
static WebServer server(80);
static Preferences prefs;

// ── Saat ────────────────────────────────────────────────────────────────────
static bool readClock(struct tm& t) {
  const time_t now = time(nullptr);
  if (now < 1735689600) return false;  // 2025 öncesi: NTP yanıtı gelmemiş
  localtime_r(&now, &t);
  return true;
}

// ── Kalıcı kayıt ────────────────────────────────────────────────────────────
static String ruleText(const Rule& r) {
  char days[8] = {0};
  for (uint8_t d = 0; d < 7; d++) days[d] = (r.days >> d) & 1 ? '1' : '0';
  char out[40];
  snprintf(out, sizeof(out), "%s,%02u:%02u,%u,%u", days, (unsigned)(r.startSec / 3600),
           (unsigned)(r.startSec / 60 % 60), (unsigned)(r.duration / 60), (unsigned)(r.relay + 1));
  return String(out);
}

static void savePlan() {
  String all;
  for (size_t i = 0; i < plan.size(); i++) all += ruleText(plan[i]) + "\n";
  prefs.putString("rules", all);
}

static void loadPlan() {
  const String all = prefs.getString("rules", "");
  int from = 0;
  while (from < (int)all.length()) {
    int to = all.indexOf('\n', from);
    if (to < 0) to = all.length();
    Rule r;
    if (parseRule(all.substring(from, to).c_str(), r)) plan.add(r);
    from = to + 1;
  }
}

// ── Röleler ─────────────────────────────────────────────────────────────────
static void writeRelay(uint8_t i, bool on) {
  relayOn[i] = on;
  digitalWrite(RELAY_PINS[i], on != (bool)RELAY_ACTIVE_LOW ? HIGH : LOW);
}

static void applyPlan() {
  struct tm t;
  const bool clockValid = readClock(t);
  const uint32_t now = clockValid ? secondOfWeek(t.tm_wday, t.tm_hour, t.tm_min, t.tm_sec) : 0;
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    const bool manual = overrides[i].active(millis());
    const bool on = decide(manual, overrides[i].on(), clockValid, plan.isOn(i, now));
    if (on == relayOn[i]) continue;
    writeRelay(i, on);
    Serial.printf("role %u %s (%s)\n", (unsigned)(i + 1), on ? "acildi" : "kapandi", manual ? "elle" : "plan");
  }
}

// ── Web ─────────────────────────────────────────────────────────────────────
// Durumu değiştiren her istek bu denetimden geçer.
static bool authorized() {
  if (WEB_PASS[0] == '\0') {
    server.send(403, "text/plain; charset=utf-8", "secrets.h içinde WEB_PASS tanımlı değil");
    return false;
  }
  if (server.authenticate(WEB_USER, WEB_PASS)) return true;
  server.requestAuthentication(DIGEST_AUTH);
  return false;
}

static void sendState() {
  struct tm t;
  char clock[32] = "";
  const bool clockValid = readClock(t);
  if (clockValid) strftime(clock, sizeof(clock), "%d.%m.%Y %H:%M:%S", &t);
  String json = String("{\"clock\":\"") + clock + "\",\"relays\":[";
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    if (i) json += ',';
    json += String("{\"on\":") + (relayOn[i] ? "true" : "false") +
            ",\"manual\":" + (overrides[i].active(millis()) ? "true" : "false");
    // Planın bir sonraki değişimine kalan saniye
    const uint32_t next = clockValid ? plan.nextChange(i, secondOfWeek(t.tm_wday, t.tm_hour, t.tm_min, t.tm_sec)) : kNever;
    if (next != kNever) json += String(",\"next\":") + String((unsigned long)next);
    json += '}';
  }
  json += "],\"rules\":[";
  for (size_t i = 0; i < plan.size(); i++) {
    if (i) json += ',';
    json += "\"" + ruleText(plan[i]) + "\"";
  }
  server.send(200, "application/json", json + "]}");
}

static void postRelay() {
  if (!authorized()) return;
  const long id = server.arg("id").toInt();
  const String mode = server.arg("mode");
  if (id < 1 || id > RELAY_COUNT || (mode != "on" && mode != "off" && mode != "auto")) {
    server.send(400, "text/plain; charset=utf-8", "Geçersiz röle veya komut");
    return;
  }
  if (mode == "auto") overrides[id - 1].clear();
  else overrides[id - 1].set(mode == "on", millis(), OVERRIDE_MS);
  applyPlan();
  server.send(204);
}

static void postRule() {
  if (!authorized()) return;
  Rule r;
  if (!parseRule(server.arg("rule").c_str(), r) || !plan.add(r)) {
    server.send(400, "text/plain; charset=utf-8", "Kural geçersiz veya plan dolu");
    return;
  }
  savePlan();
  server.send(204);
}

static void deleteRule() {
  if (!authorized()) return;
  const long i = server.hasArg("index") ? server.arg("index").toInt() : -1;
  if (i < 0 || !plan.remove((size_t)i)) {
    server.send(404, "text/plain; charset=utf-8", "Kural bulunamadı");
    return;
  }
  savePlan();
  server.send(204);
}

void setup() {
  // Önce kapalı seviyeyi yaz, sonra çıkışa al: açılışta röle titremesin.
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    writeRelay(i, false);
    pinMode(RELAY_PINS[i], OUTPUT);
    writeRelay(i, false);
  }
  Serial.begin(115200);
  prefs.begin("plan", false);
  loadPlan();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTzTime(TIMEZONE, NTP_SERVER);

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/relay", HTTP_POST, postRelay);
  server.on("/api/rules", HTTP_POST, postRule);
  server.on("/api/rules/delete", HTTP_POST, deleteRule);
  server.begin();
  Serial.printf("%u kural yuklendi\n", (unsigned)plan.size());
}

void loop() {
  static uint32_t last = 0;
  static bool wasConnected = false;
  server.handleClient();

  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) Serial.printf("panel: http://%s/\n", WiFi.localIP().toString().c_str());
  wasConnected = connected;

  if (millis() - last >= 250) {
    last = millis();
    applyPlan();
  }
  delay(2);
}
