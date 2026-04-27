#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL32oKS9uZf"
#define BLYNK_TEMPLATE_NAME "My room"
#define BLYNK_AUTH_TOKEN "4aM-TPgPeVWvhCGGTA_-DSLLmOLJmNz5"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Preferences.h>
#include <ArduinoOTA.h>

// ---------- WiFi ----------
char ssid[] = "RaviHome";
char pass[] = "23091978";

// ---------- Pins ----------
#define RELAY_LIGHT 26
#define RELAY_FAN   27

#define SW_LIGHT 4
#define SW_FAN   5

Preferences prefs;

bool lightState;
bool fanState;

bool lastSwLight = HIGH;
bool lastSwFan   = HIGH;

BlynkTimer timer;

// =========================
// Apply Outputs
// =========================
void applyOutputs() {
  digitalWrite(RELAY_LIGHT, lightState ? LOW : HIGH);
  digitalWrite(RELAY_FAN,   fanState   ? LOW : HIGH);
}

// =========================
// Save State
// =========================
void saveState() {
  prefs.putBool("light", lightState);
  prefs.putBool("fan", fanState);
}

// =========================
// Blynk Controls
// =========================
BLYNK_WRITE(V0) {
  lightState = param.asInt();
  applyOutputs();
  saveState();
}

BLYNK_WRITE(V1) {
  fanState = param.asInt();
  applyOutputs();
  saveState();
}

// =========================
// Manual Switch Logic
// =========================
void checkSwitches() {

  bool swL = digitalRead(SW_LIGHT);
  bool swF = digitalRead(SW_FAN);

  if (swL != lastSwLight) {
    lightState = (swL == LOW);
    applyOutputs();
    if (Blynk.connected()) Blynk.virtualWrite(V0, lightState);
    saveState();
    delay(200);
  }

  if (swF != lastSwFan) {
    fanState = (swF == LOW);
    applyOutputs();
    if (Blynk.connected()) Blynk.virtualWrite(V1, fanState);
    saveState();
    delay(200);
  }

  lastSwLight = swL;
  lastSwFan   = swF;
}

// =========================
// WiFi + Blynk Background Connect
// =========================
void connectNetwork() {

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ssid, pass);
    return;
  }

  if (!Blynk.connected()) {
    Blynk.connect();
  }
}

// =========================
// Setup
// =========================
void setup() {

  Serial.begin(115200);

  pinMode(RELAY_LIGHT, OUTPUT);
  pinMode(RELAY_FAN, OUTPUT);

  pinMode(SW_LIGHT, INPUT_PULLUP);
  pinMode(SW_FAN, INPUT_PULLUP);

  prefs.begin("states", false);

  lightState = prefs.getBool("light", false);
  fanState   = prefs.getBool("fan", false);

  applyOutputs();

  // Start WiFi (non-blocking)
  WiFi.begin(ssid, pass);

  // Configure Blynk but don't block
  Blynk.config(BLYNK_AUTH_TOKEN);

  // Background connection retry
  timer.setInterval(5000L, connectNetwork);

  // ---------- OTA SETUP ----------
  ArduinoOTA.setHostname("Room-Automation");

  ArduinoOTA.onStart([]() {
    Serial.println("OTA Start");
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA End");
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA Error[%u]\n", error);
  });

  ArduinoOTA.begin();
}

// =========================
// Loop
// =========================
void loop() {

  checkSwitches();

  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
    ArduinoOTA.handle();  // OTA handler
  }

  timer.run();
}