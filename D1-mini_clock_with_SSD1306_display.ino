#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include <NTPClient.h>

// WLAN Zugangsdaten
const char* ssid     = "WLAN_G";
const char* password = "susannemax4711";

// Display Settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// NTPClient: Offset 0 für UTC!
NTPClient timeClient("pool.ntp.org", 0);

// Frosch-Bitmap (16x16 Pixel)
const unsigned char frogIcon [] PROGMEM = {
  0x00,0x00,0x38,0x1C,0x44,0x22,0x82,0x41,
  0x82,0x41,0xC7,0xE3,0x7C,0x3E,0x38,0x1C,
  0x38,0x1C,0x6C,0x36,0x44,0x22,0x44,0x22,
  0x38,0x1C,0x44,0x22,0x82,0x41,0x00,0x00
};

// Sommerzeit-Berechnung für Deutschland/Europa
bool isSummerTime(int year, int month, int day, int hour) {
  int lastMarchSunday = 31 - ((5 + year * 5 / 4) % 7);
  int lastOctoberSunday = 31 - ((2 + year * 5 / 4) % 7);
  if (month < 3 || month > 10) return false;
  if (month > 3 && month < 10) return true;
  if (month == 3) {
    if (day < lastMarchSunday) return false;
    if (day > lastMarchSunday) return true;
    return (hour >= 2);
  }
  if (month == 10) {
    if (day < lastOctoberSunday) return true;
    if (day > lastOctoberSunday) return false;
    return (hour < 3);
  }
  return false;
}

// Animation: Frosch springt von rechts nach Mitte und zurück
#define FROG_SIZE 16
#define FROG_TOP 0
#define FROG_RIGHT (SCREEN_WIDTH - FROG_SIZE)
#define FROG_MIDDLE ((SCREEN_WIDTH - FROG_SIZE) / 2)
int frogFrame = 0;
const int frogTotalFrames = 40; // je höher, desto langsamer die Animation

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  int wifiTries = 0;
  while (WiFi.status() != WL_CONNECTED && wifiTries < 30) {
    delay(500); Serial.print(".");
    wifiTries++;
  }
  Serial.println("\nWiFi verbunden. IP Adresse: " + WiFi.localIP().toString());
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 Initialisierung fehlgeschlagen"));
    while (true);
  }
  display.clearDisplay();
  timeClient.begin();
}

void loop() {
  timeClient.update();
  String ntpTime = timeClient.getFormattedTime(); // "HH:MM:SS" UTC
  int hour = ntpTime.substring(0,2).toInt();
  int minute = ntpTime.substring(3,5).toInt();

  // --- MANUELL das aktuelle Datum setzen (oder von RTC holen)
  int year = 2025;     // <- Hier das aktuelle Jahr eintragen!
  int month = 8;       // <- Hier den aktuellen Monat eintragen!
  int day = 6;         // <- Hier den aktuellen Tag eintragen!

  // Berlin: UTC+1 Winter, UTC+2 Sommer
  int offset = isSummerTime(year, month, day, hour) ? 2 : 1;
  int berlinHour = hour + offset;
  if (berlinHour >= 24) berlinHour -= 24;

  char buf[6];
  snprintf(buf, sizeof(buf), "%02d:%02d", berlinHour, minute);

  display.clearDisplay();

  // Uhrzeit zentriert
  display.setTextSize(4);
  display.setTextColor(SSD1306_WHITE);
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
  int16_t x = (SCREEN_WIDTH - w) / 2;
  int16_t y = (SCREEN_HEIGHT - h) / 2 + 10;

  display.setCursor(x, y);
  display.println(buf);

  // Name "Helena" oben links
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Helena");

  // Animation: Frosch springt von rechts nach Mitte und zurück
  int frogX;
  if (frogFrame < frogTotalFrames / 2) {
    // Von rechts nach Mitte
    frogX = FROG_RIGHT - ((FROG_RIGHT - FROG_MIDDLE) * frogFrame) / (frogTotalFrames / 2);
  } else {
    // Von Mitte zurück nach rechts
    frogX = FROG_MIDDLE + ((FROG_RIGHT - FROG_MIDDLE) * (frogFrame - frogTotalFrames / 2)) / (frogTotalFrames / 2);
  }
  display.drawBitmap(frogX, FROG_TOP, frogIcon, FROG_SIZE, FROG_SIZE, SSD1306_WHITE);

  frogFrame = (frogFrame + 1) % frogTotalFrames;

  display.display();

  delay(50); // Animation-Geschwindigkeit
}
