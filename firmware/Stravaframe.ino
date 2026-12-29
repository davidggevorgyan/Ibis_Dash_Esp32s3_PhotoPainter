// ╔══════════════════════════════════════════════════════════════════════════════╗
// ║                       STRAVAFRAME - USER READY VERSION                       ║
// ║                                                                              ║
// ║  VERSION 5.1 - SMART REFRESH + CYCLING SPORTS                                ║
// ║  • NEW: No unnecessary screen redraws (only draws when data changes)         ║
// ║  • NEW: Goal-exceeded display (+% and +km above goal)                        ║
// ║  • NEW: Cycling mode auto-includes all Strava ride variants                  ║
// ║  • NEW: Cycling shows Average Speed instead of Pace                          ║
// ║  • USB Composite Device (CDC + HID) prevents PC power management             ║
// ║  • Board identifies as "Stravaframe" in Device Manager!                      ║
// ║  • NEVER sleeps on USB - foolproof triple verification                       ║
// ║  • Retries failed battery readings instead of showing a made-up level        ║
// ║                                                                              ║
// ║  CHANGES FROM V4.0:                                                          ║
// ║  1. Prevent unnecessary redraws: screen only updates when new activity       ║
// ║     detected. Button press always redraws.                                   ║
// ║  2. Goal exceeded: shows +% and +km instead of "X km to go"                 ║
// ║  3. Cycling: sport=Ride auto-includes Ride, VirtualRide, EBikeRide,          ║
// ║     GravelRide, MountainBikeRide, Handcycle, Velomobile. Latest activity     ║
// ║     shows Average Speed (km/h) instead of Pace.                              ║
// ║                                                                              ║
// ║  This version has NO personal credentials - ready for end users!             ║
// ║  All configuration is stored in NVS (flash) and set via the settings page    ║
// ║  or the Stravaframe Setup app.                                               ║
// ║                                                                              ║
// ║  FIRST TIME SETUP:                                                           ║
// ║  1. Upload this sketch to your ESP32-S3-PhotoPainter                         ║
// ║  2. You'll see the setup screen                                              ║
// ║  3. Press KEY, or connect USB-C and open the Stravaframe Setup app           ║
// ║  4. Configure WiFi + Strava and save                                         ║
// ║  5. The board becomes a Strava dashboard!                                    ║
// ║                                                                              ║
// ║  USB IDENTITY (how PCs see this board):                                      ║
// ║  • Product Name: "Stravaframe"                                               ║
// ║  • Manufacturer: "Stravaframe"                                               ║
// ║  • Shows as composite device: USBSerial Port + HID                           ║
// ║  • PCs will NOT aggressively power-manage this device                        ║
// ║                                                                              ║
// ║  ARDUINO IDE SETTINGS:                                                       ║
// ║  >> Board: ESP32S3 Dev Module                                                ║
// ║  >> Flash Mode: DIO (NOT OPI!)                                               ║
// ║  >> USB CDC On Boot: "Disabled"                                              ║
// ║  >> USB Mode: "USB-OTG (TinyUSB)"                                            ║
// ║                                                                              ║
// ║  Hardware: Waveshare ESP32-S3-PhotoPainter                                   ║
// ║  ESP32 Board Version: 2.0.17                                                 ║
// ╚══════════════════════════════════════════════════════════════════════════════╝

// =============================================================================
// SECTION 1: LIBRARY INCLUDES
// =============================================================================

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>
#include <SPI.h>
#include <GxEPD2_7C.h>

#include "screen_fonts.h"

#include <Wire.h>
#include "XPowersLib.h"
#include "esp_sleep.h"
#include "driver/rtc_io.h"
#include "esp_task_wdt.h"
#include "esp_int_wdt.h"
#include <nvs_flash.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include <Preferences.h>

// USB Composite Device - Makes board identify as "Stravaframe" to PCs
// CDC (serial) + HID (prevents aggressive USB power management)
#include "USB.h"
#include "USBHID.h"
#include "USBCDC.h"

// In USB-OTG (TinyUSB) mode with "USB CDC On Boot: Disabled",
// the core does NOT auto-create a USBSerial object.
// We declare our own USBCDC instance here. All serial communication
// in this sketch uses USBSerial so it goes through the USB COM port.
USBCDC USBSerial;

#include "ota_update.h"
#include "firmware_version.h"
#include "settings_logic.h"
#include "power_logic.h"
#include "totals_json.h"
#include "settings_store.h"
#include "strava_client.h"
#include "strava_paging.h"
#include "timezone_logic.h"
#include "dashboard.h"
#include "layout_logic.h"
#include "display.h"
#include "qr_screen.h"
#include "web_auth.h"
#include "web_server.h"
#include "wifi_setup.h"

bool otaCheckRequested = false;
bool updateTrialRunning = false;


// =============================================================================
// SECTION 2: HARDWARE PIN DEFINITIONS
// =============================================================================

#define PMU_SDA 47
#define PMU_SCL 48
#define PMU_IRQ 21

static const int ACT_LED_PIN = 42;
static const int BOOT_BUTTON_PIN = 0;
static const int USER_BUTTON_PIN = 4;  // KEY button
static const int PWR_BUTTON_PIN = 5;


// =============================================================================
// SECTION 3: CONFIGURATION CONSTANTS
// =============================================================================

static const float LOW_BATTERY_THRESHOLD = 15.0;
static const int W = 800;
static const int H = 480;
static const int WATCHDOG_TIMEOUT_SECONDS = 120;
static const int CRASH_LOOP_THRESHOLD = 3;
static const int FACTORY_RESET_HOLD_MS = 5000;

// KEY button: released after 10 s forgets the secrets. Still down after 30 s is
// a stuck key, which must never wipe anything.
static const unsigned long KEY_FORGET_MS = 10 * 1000UL;
static const unsigned long KEY_STUCK_MS = 30 * 1000UL;
static const unsigned long SETTINGS_PAGE_MS = 10 * 60 * 1000UL;
// Time for the phone to read the result before the hotspot goes.
static const unsigned long HOTSPOT_LINGER_MS = 15 * 1000UL;

// Pairing mode duration
#define PAIRING_MODE_DURATION_MS (30 * 60 * 1000UL)  // 30 minutes

// Default sleep durations (can be overridden by user settings)
#define DISPLAY_REFRESH_UNCONFIGURED_MS (5 * 60 * 1000UL)              // 5 minutes

#define uS_TO_S_FACTOR 1000000ULL

// Tracking period options
#define TRACK_YEARLY   0
#define TRACK_MONTHLY  1
#define TRACK_WEEKLY   2

// Sport type options
#define SPORT_RUN   "Run"
#define SPORT_RIDE  "Ride"
#define SPORT_SWIM  "Swim"
#define SPORT_HIKE  "Hike"
#define SPORT_WALK  "Walk"


// =============================================================================
// SECTION 4: RTC MEMORY VARIABLES (survive deep sleep)
// =============================================================================

RTC_DATA_ATTR int bootCount = 0;
RTC_DATA_ATTR bool wasManualWake = false;
RTC_DATA_ATTR time_t lastStravaFetchEpoch = 0;
RTC_DATA_ATTR time_t lastUpdateEpoch = 0;  // last dashboard update, successful or not
RTC_DATA_ATTR time_t lastNtpSyncEpoch = 0;  // Track when we last synced NTP
RTC_DATA_ATTR int dashYear = 0;
RTC_DATA_ATTR int dashMonth = 0;
RTC_DATA_ATTR int dashWeek = 0;
RTC_DATA_ATTR Totals totals;
RTC_DATA_ATTR char totalsKey[64] = {0};  // period, start date and sport the totals belong to
RTC_DATA_ATTR int rapidBootCount = 0;

// Token caching - survives deep sleep
RTC_DATA_ATTR char cachedAccessToken[256] = {0};
RTC_DATA_ATTR time_t tokenExpiresAt = 0;

// ── Change #1: Smart redraw tracking ─────────────────────────────────────────
// We compare these "snapshot" values against freshly-fetched data.
// If nothing changed, we skip the display refresh (saves e-ink life and time).
// Stored in RTC so they survive deep sleep.
RTC_DATA_ATTR float  lastDrawnKmDone         = -1.0;  // -1 = never drawn
RTC_DATA_ATTR int    lastDrawnActivitiesCount = -1;
RTC_DATA_ATTR size_t lastDrawnNumbers         = 0;   // hash of the goal and the chosen stats as shown
RTC_DATA_ATTR long   lastDrawnDay             = -1;  // localDay(); the target line moves daily
RTC_DATA_ATTR size_t lastDrawnTitle           = 0;   // hash; a renamed activity changes the header
RTC_DATA_ATTR bool   lastDrawnCharged         = false;


// =============================================================================
// SECTION 5: GLOBAL VARIABLES
// =============================================================================

XPowersAXP2101 PMU;
Preferences preferences;
String serialInputBuffer = "";

EpdDisplay display(GxEPD2_730c_GDEP073E01(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// ===== USB COMPOSITE DEVICE =====
// Minimal HID report descriptor - presents as a "vendor defined" HID device
// This is intentionally a no-op: it never sends reports, it just exists
// so Windows treats the whole USB composite as a HID device and refuses
// to power-manage it aggressively (Windows never suspends keyboards/mice/HID)
static const uint8_t hidReportDescriptor[] = {
  0x06, 0x00, 0xFF,  // Usage Page (Vendor Defined 0xFF00)
  0x09, 0x01,        // Usage (Vendor Usage 1)
  0xA1, 0x01,        // Collection (Application)
  0x09, 0x01,        //   Usage (Vendor Usage 1)
  0x15, 0x00,        //   Logical Minimum (0)
  0x26, 0xFF, 0x00,  //   Logical Maximum (255)
  0x75, 0x08,        //   Report Size (8)
  0x95, 0x01,        //   Report Count (1)
  0x81, 0x02,        //   Input (Data, Variable, Absolute)
  0xC0               // End Collection
};

// HID device instance
USBHID usbHid;
bool usbCompositeStarted = false;

// ===== USER CONFIGURATION (loaded from NVS, set via the page or serial) =====
// These start BLANK - user must configure via app
String WIFI_SSID = "";
String WIFI_PASS = "";
String CLIENT_ID = "";
String CLIENT_SECRET = "";
String REFRESH_TOKEN = "";
String SPORT_TYPE = "Run";
String CUSTOM_TITLE = "";        // Header text; blank = the latest activity's name
int REFRESH_HOURS = 12;          // Refresh interval in hours
int TRACK_PERIOD = TRACK_YEARLY; // 0=yearly, 1=monthly, 2=weekly
const char* TIMEZONE_RULE = "UTC0"; // TZ for the chosen time zone

// Runtime state
String accessToken = "";
String lastTitle = "";
String lastLine = "";
String lastPolyline = "";
Latest latest;               // Numbers of the last activity
YearLog yearLog;             // Day by day, only for a yearly goal
String lastDateStr = "";     // Last activity date e.g. "2026-01-02"
bool isUsbConnected = false;
bool wasUsbConnected = false;
float batteryPercentage = BATTERY_UNKNOWN;
float batteryVoltage = 0.0;
bool lowBatteryMode = false;
bool isCharging = false;
bool chargeDone = false;     // the charger reports a full battery
String lastUpdateDate = "";  // e.g. "2026-01-02"
unsigned long lastDisplayRefresh = 0;
unsigned long lastStravaCheck = 0;
bool inSafeMode = false;

// Setup state - determined by checking if WiFi credentials exist
bool isConfigured = false;

// Sleep control flag - set by serial commands to trigger sleep after command completes
bool sleepRequested = false;

// The page opened with KEY or for setup: keeps the frame and its server up, also on battery.
bool settingsPageOpen = false;
bool qrOnScreen = false;
unsigned long settingsOpenedAt = 0;
unsigned long hotspotSavedAt = 0;  // when the hotspot page saved a network; 0 = not


// =============================================================================
// SECTION 7: CONFIGURATION MANAGEMENT
// =============================================================================

void loadConfiguration() {
  USBSerial.println("=== Loading Configuration from NVS ===");
  
  Settings s = settingsLoad();
  WIFI_SSID = s.ssid;
  WIFI_PASS = s.wifiPassword;
  CLIENT_ID = s.clientId;
  CLIENT_SECRET = s.clientSecret;
  REFRESH_TOKEN = s.refreshToken;
  SPORT_TYPE = s.sport;
  CUSTOM_TITLE = s.title;
  REFRESH_HOURS = s.refreshHours;
  TRACK_PERIOD = s.trackPeriod;
  TIMEZONE_RULE = timezoneRule(s.timezone.c_str());
  // Deep sleep keeps the clock but not the zone.
  setenv("TZ", TIMEZONE_RULE, 1);
  tzset();
  
  // Determine if board is configured (has WiFi credentials)
  isConfigured = (WIFI_SSID.length() > 0);
  
  USBSerial.println("[OK] Configuration loaded:");
  USBSerial.print("  Configured: "); USBSerial.println(isConfigured ? "YES" : "NO");
  USBSerial.print("  WiFi SSID: "); USBSerial.println(WIFI_SSID.length() > 0 ? WIFI_SSID : "(not set)");
  USBSerial.print("  Sport Type: "); USBSerial.println(SPORT_TYPE);
  USBSerial.print("  Goal type: "); USBSerial.println(s.goalType);
  USBSerial.print("  Refresh Hours: "); USBSerial.println(REFRESH_HOURS);
  USBSerial.print("  Track Period: "); 
  switch(TRACK_PERIOD) {
    case TRACK_WEEKLY: USBSerial.println("Weekly"); break;
    case TRACK_MONTHLY: USBSerial.println("Monthly"); break;
    default: USBSerial.println("Yearly"); break;
  }
  USBSerial.println();
}

bool hasStravaCredentials() {
  return (CLIENT_ID.length() > 0 && CLIENT_SECRET.length() > 0 && REFRESH_TOKEN.length() > 0);
}


// =============================================================================
// SECTION 8: WATCHDOG & STABILITY FUNCTIONS
// =============================================================================

void initWatchdog() {
  esp_task_wdt_init(WATCHDOG_TIMEOUT_SECONDS, true);
  esp_task_wdt_add(NULL);
}

void feedWatchdog() {
  esp_task_wdt_reset();
}

bool checkCrashLoop() {
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  
  if (wakeup_reason == ESP_SLEEP_WAKEUP_UNDEFINED) {
    rapidBootCount++;
    if (rapidBootCount >= 5) {
      USBSerial.println("WARNING: CRASH LOOP DETECTED!");
      return true;
    }
  } else {
    rapidBootCount = 0;
  }
  return false;
}

void resetCrashCounter() {
  rapidBootCount = 0;
}

bool checkFactoryReset() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    USBSerial.println("BOOT button held - checking for factory reset...");
    
    for (int i = 0; i < 5; i++) {
      digitalWrite(ACT_LED_PIN, HIGH);
      delay(100);
      digitalWrite(ACT_LED_PIN, LOW);
      delay(100);
      feedWatchdog();
    }
    
    unsigned long startTime = millis();
    
    while (digitalRead(BOOT_BUTTON_PIN) == LOW) {
      if (millis() - startTime >= FACTORY_RESET_HOLD_MS) {
        USBSerial.println("FACTORY RESET TRIGGERED!");
        
        for (int i = 0; i < 10; i++) {
          digitalWrite(ACT_LED_PIN, HIGH);
          delay(50);
          digitalWrite(ACT_LED_PIN, LOW);
          delay(50);
        }
        
        // Erase all configuration
        preferences.begin("config", false);
        preferences.clear();
        preferences.end();
        authForget();
        
        nvs_flash_erase();
        nvs_flash_init();
        
        bootCount = 0;
        rapidBootCount = 0;
        lastStravaFetchEpoch = 0;
        totals = Totals();
        
        // Reset smart-redraw snapshot
        lastDrawnKmDone = -1.0;
        lastDrawnActivitiesCount = -1;
        
        USBSerial.println("[OK] Factory reset complete - restarting...");
        delay(500);
        ESP.restart();
        return true;
      }
      
      digitalWrite(ACT_LED_PIN, (millis() / 200) % 2);
      delay(10);
      feedWatchdog();
    }
  }
  return false;
}

void enterSafeMode() {
  USBSerial.println("*** SAFE MODE ***");
  inSafeMode = true;
  
  SPI.begin(EPD_SCK, EPD_MISO, EPD_MOSI, EPD_CS);
  display.init(115200, true, 2, false);
  display.setRotation(2);
  
  display.setFullWindow();
  display.firstPage();
  
  do {
    feedWatchdog();
    display.fillScreen(GxEPD_WHITE);
    display.fillRect(0, 0, W, 100, GxEPD_RED);
    display.setFont(&fonnts_com_Maison_Neue_Bold24pt7b);
    display.setTextColor(GxEPD_WHITE);
    display.setCursor(200, 65);
    display.print("SAFE MODE");
    
    display.setFont(&fonnts_com_Maison_Neue_Light18pt7b);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(50, 200);
    display.print("Hold BOOT button 5 seconds to reset");
  } while (display.nextPage());
  
  while (true) {
    feedWatchdog();
    checkFactoryReset();
    delay(100);
    digitalWrite(ACT_LED_PIN, (millis() / 1000) % 2);
  }
}


// =============================================================================
// SECTION 9: PMU FUNCTIONS
// =============================================================================

void pmu_irq_init() {
  pinMode(PMU_IRQ, INPUT_PULLUP);
  
  // Verify PMU IRQ pin state
  int irqState = digitalRead(PMU_IRQ);
  USBSerial.print("PMU IRQ pin (GPIO 21) state: ");
  USBSerial.println(irqState ? "HIGH" : "LOW");
  
  // Configure PMU to generate IRQ on USB events
  if (PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL)) {
    PMU.clearIrqStatus();
    
    // Enable USB insertion/removal interrupts
    PMU.enableIRQ(XPOWERS_AXP2101_VBUS_INSERT_IRQ);
    PMU.enableIRQ(XPOWERS_AXP2101_VBUS_REMOVE_IRQ);
    
    USBSerial.println("  ✓ PMU USB interrupts enabled");
  } else {
    USBSerial.println("  ⚠ PMU interrupt setup failed");
  }
}

void pmu_configure_awake() {
  feedWatchdog();
  
  PMU.disableSleep();
  PMU.setVbusCurrentLimit(XPOWERS_AXP2101_VBUS_CUR_LIM_2000MA);
  PMU.disableVbusVoltageMeasure();
  
  PMU.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
  PMU.setPowerKeyPressOnTime(XPOWERS_POWERON_128MS);
  PMU.setChargingLedMode(XPOWERS_CHG_LED_OFF);
  PMU.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V1);
  PMU.setPrechargeCurr(XPOWERS_AXP2101_PRECHARGE_50MA);
  PMU.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_200MA);
  
  PMU.setDC1Voltage(3300);
  PMU.setALDO1Voltage(3300); PMU.enableALDO1();
  PMU.setALDO2Voltage(3300); PMU.enableALDO2();
  PMU.setALDO3Voltage(3300); PMU.enableALDO3();
  PMU.setALDO4Voltage(3300); PMU.enableALDO4();
  
  PMU.enableBattVoltageMeasure();
  PMU.enableBattDetection();
  PMU.clearIrqStatus();
  
  feedWatchdog();
}

void pmu_prepare_for_esp32_sleep() {
  feedWatchdog();
  
  USBSerial.println("Preparing PMU for deep sleep...");
  
  // Clear any pending interrupts
  PMU.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  PMU.clearIrqStatus();
  
  // CRITICAL: Enable USB insertion interrupt to wake from sleep
  PMU.enableIRQ(XPOWERS_AXP2101_VBUS_INSERT_IRQ);  // Wake on USB plug-in
  PMU.enableIRQ(XPOWERS_AXP2101_VBUS_REMOVE_IRQ);  // Detect USB removal
  
  // Keep essential power rails on during sleep
  PMU.disableSleep();
  PMU.enableALDO3();  // Keep display rail alive
  PMU.enableALDO4();  // Keep other peripherals alive
  
  USBSerial.println("[OK] PMU ready - will wake on USB connection");
}

void printBatteryStatus() {
  feedWatchdog();
  
  // Re-read PMU to ensure fresh values
  PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
  delay(100);
  
  isUsbConnected = PMU.isVbusIn();
  batteryVoltage = PMU.getBattVoltage() / 1000.0;
  
  // Check charging status - isCharging returns true when actively charging
  // When battery is full and USB connected, isCharging will be false
  isCharging = PMU.isCharging();
  chargeDone = isUsbConnected && PMU.getChargerStatus() == XPOWERS_AXP2101_CHG_DONE_STATE;
  
  int percent = batteryPercent(batteryVoltage, isUsbConnected);
  for (int i = 0; percent == BATTERY_UNKNOWN && i < 5; i++) {
    delay(200);
    batteryVoltage = PMU.getBattVoltage() / 1000.0;
    percent = batteryPercent(batteryVoltage, isUsbConnected);
  }
  if (percent != BATTERY_UNKNOWN) {
    batteryPercentage = percent;
  } else {
    USBSerial.println("Could not read the battery - keeping the last level");
  }
  
  if (chargeDone) batteryPercentage = 100;
  
  // CRITICAL FIX: NEVER enable low battery mode when USB connected
  if (isUsbConnected || USBSerial) {
    lowBatteryMode = false;
  } else {
    lowBatteryMode = batteryPercentage != BATTERY_UNKNOWN && batteryPercentage < LOW_BATTERY_THRESHOLD;
  }
  
  USBSerial.print("Battery: ");
  USBSerial.print(batteryPercentage);
  USBSerial.print("% (");
  USBSerial.print(batteryVoltage, 2);
  USBSerial.print("V)");
  
  if (isUsbConnected) {
    if (isCharging) {
      USBSerial.print(" [CHARGING]");
    } else if (chargeDone || batteryPercentage >= 95) {
      USBSerial.print(" [CHARGED]");
    } else {
      USBSerial.print(" [USB]");
    }
  }
  USBSerial.println();
}


// =============================================================================
// SECTION 10: USB COMPOSITE DEVICE INITIALIZATION
// =============================================================================

class DummyHID : public USBHIDDevice {
public:
  DummyHID() {}
  
  uint16_t _onGetDescriptor(uint8_t* buffer) {
    memcpy(buffer, hidReportDescriptor, sizeof(hidReportDescriptor));
    return sizeof(hidReportDescriptor);
  }
  
  void _onOutput(uint8_t report_id, const uint8_t* buffer, uint16_t len) {
    // Intentionally empty
  }
};

DummyHID dummyHidDevice;

void initUSBComposite() {
  USB.productName("Stravaframe");
  USB.manufacturerName("Stravaframe");
  USB.VID(0x303A);
  USB.PID(0x8001);
  
  usbHid.addDevice(&dummyHidDevice, sizeof(hidReportDescriptor));
  usbHid.begin();
  
  USBSerial.begin();
  USBSerial.setTxTimeoutMs(0);
  
  USB.begin();
  
  usbCompositeStarted = true;
}


// =============================================================================
// SECTION 11: DISPLAY LOW-LEVEL FUNCTIONS
// =============================================================================

void epd_wait_busy() {
  unsigned long startTime = millis();
  unsigned long lastYield = millis();
  
  while (digitalRead(EPD_BUSY) == LOW) {
    delay(10);
    if (millis() - lastYield >= 100) {
      feedWatchdog();
      yield();
      lastYield = millis();
    }
    if (millis() - startTime > 60000) {
      USBSerial.println("Display timeout!");
      return;
    }
  }
  yield();
  feedWatchdog();
}

void epd_hardware_reset() {
  digitalWrite(EPD_RST, HIGH);
  delay(50);
  digitalWrite(EPD_RST, LOW);
  delay(20);
  digitalWrite(EPD_RST, HIGH);
  delay(50);
  epd_wait_busy();
}

void epd_deep_init() {
  feedWatchdog();
  epd_hardware_reset();
  delay(80);
  epd_wait_busy();
}

void blinkLED(int times) {
  for(int i = 0; i < times; i++) {
    digitalWrite(ACT_LED_PIN, HIGH);
    delay(100);
    digitalWrite(ACT_LED_PIN, LOW);
    delay(100);
  }
}


// =============================================================================
// SECTION 13: SETUP SCREEN (shown when not configured)
// =============================================================================

void drawSetupScreen() {
  USBSerial.println("=== Drawing Setup Screen ===");
  feedWatchdog();
  
  USBSerial.println("Stabilizing power...");
  delay(2000);
  feedWatchdog();
  
  PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
  delay(500);
  feedWatchdog();
  
  esp_task_wdt_delete(NULL);
  
  display.setFullWindow();
  display.firstPage();
  
  do {
    feedWatchdog();
    display.fillScreen(GxEPD_WHITE);
    
    display.fillRect(0, 0, W, 80, GxEPD_RED);
    display.setFont(&fonnts_com_Maison_Neue_Bold24pt7b);
    display.setTextColor(GxEPD_WHITE);
    
    int16_t tx, ty;
    uint16_t tw, th;
    String headerText = "STRAVAFRAME SETUP";
    display.getTextBounds(headerText, 0, 0, &tx, &ty, &tw, &th);
    display.setCursor((W - tw) / 2, 55);
    display.print(headerText);
    
    // Three lines centred below the header bar.
    int textStartY = 235;
    int lineSpacing = 55;
    
    display.setFont(&fonnts_com_Maison_Neue_Bold18pt7b);
    display.setTextColor(GxEPD_BLACK);
    
    String line1 = "Press the KEY button to set up";
    display.getTextBounds(line1, 0, 0, &tx, &ty, &tw, &th);
    display.setCursor((W - tw) / 2, textStartY);
    display.print(line1);
    
    display.setFont(&fonnts_com_Maison_Neue_Light15pt7b);
    
    String line2 = "Then follow the screen with your phone";
    display.getTextBounds(line2, 0, 0, &tx, &ty, &tw, &th);
    display.setCursor((W - tw) / 2, textStartY + lineSpacing);
    display.print(line2);
    
    String line3 = "Or connect USB-C to a computer";
    display.getTextBounds(line3, 0, 0, &tx, &ty, &tw, &th);
    display.setCursor((W - tw) / 2, textStartY + lineSpacing * 2);
    display.print(line3);
    
  } while (display.nextPage());
  
  epd_wait_busy();
  
  delay(500);
  PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
  pmu_configure_awake();
  delay(500);
  
  esp_task_wdt_add(NULL);
  feedWatchdog();
  
  USBSerial.println("Setup screen complete!");
}


// =============================================================================
// SECTION 14: WIFI & TIME FUNCTIONS
// =============================================================================

void connectWiFi() {
  if (WIFI_SSID.length() == 0) {
    USBSerial.println("No WiFi credentials - skipping connection");
    return;
  }
  
  // The settings page keeps Wi-Fi up on USB; there is nothing to do then.
  if (webRunning() && WiFi.status() == WL_CONNECTED && WiFi.SSID() == WIFI_SSID) return;
  
  if (hotspotRunning()) wifiOff();
  
  USBSerial.print("Connecting to WiFi: ");
  USBSerial.println(WIFI_SSID);
  
  for (int i = 0; i < 3; i++) {
    delay(1000);
    feedWatchdog();
  }
  
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.begin(WIFI_SSID.c_str(), WIFI_PASS.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    handleSerialCommands();
    delay(500);
    USBSerial.print(".");
    attempts++;
    feedWatchdog();
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    USBSerial.println(" Connected!");
    USBSerial.print("IP: ");
    USBSerial.println(WiFi.localIP());
    WiFi.setTxPower(WIFI_POWER_19_5dBm);
  } else {
    USBSerial.println(" FAILED!");
  }
}

static unsigned long wifiTriedAt = 0;  // last background attempt; 0 = try now

void wifiOff() {
  webStop();
  hotspotStop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiTriedAt = 0;
}

bool onUsbPower() {
  return PMU.isVbusIn() || USBSerial;
}

// Leaves Wi-Fi up while the settings page is being served.
void disconnectWiFi() {
  if (webRunning() && (settingsPageOpen || onUsbPower())) return;
  wifiOff();
}

// Called from loop(): on USB power, or while the page is open. Never blocks while connecting.
void serveSettingsPage() {
  if (updateTrialRunning) return;
  if (hotspotRunning()) {
    hotspotLoop();
    webLoop();
    return;
  }
  bool connected = WiFi.status() == WL_CONNECTED;
  
  // The saved network was changed or removed: leave the old one.
  if (webRunning() && (WIFI_SSID.length() == 0 || (connected && WiFi.SSID() != WIFI_SSID))) {
    wifiOff();
    return;
  }
  if (WIFI_SSID.length() == 0) return;
  
  if (connected && WiFi.SSID() == WIFI_SSID) {
    if (!webRunning()) {
      WiFi.setTxPower(WIFI_POWER_19_5dBm);
      webStart();
    }
    webLoop();
  } else if (wifiTriedAt == 0 || millis() - wifiTriedAt >= 30000) {
    wifiTriedAt = millis();
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_11dBm);
    WiFi.begin(WIFI_SSID.c_str(), WIFI_PASS.c_str());
  }
}

void logWebMemory() {
  if (!webRunning()) return;
  USBSerial.printf("[web] free heap %u, lowest %u, largest block %u\n", ESP.getFreeHeap(),
                   ESP.getMinFreeHeap(), ESP.getMaxAllocHeap());
}

void initTime() {
  time_t now;
  time(&now);
  if (lastNtpSyncEpoch > 0 && (now - lastNtpSyncEpoch) < 43200) {
    USBSerial.println("NTP sync skipped (synced within 12h)");
    return;
  }
  
  USBSerial.println("Syncing time with NTP...");
  configTzTime(TIMEZONE_RULE, "pool.ntp.org", "time.nist.gov");
  
  struct tm timeinfo;
  int attempts = 0;
  while (!getLocalTime(&timeinfo) && attempts < 10) {
    delay(500);
    attempts++;
    feedWatchdog();
  }
  
  if (getLocalTime(&timeinfo)) {
    USBSerial.print("Time synced: ");
    USBSerial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
    time(&lastNtpSyncEpoch);
  }
}


// =============================================================================
// SECTION 15: STRAVA API FUNCTIONS
// =============================================================================

static const int ACTIVITIES_PER_PAGE = 100;
static const int MAX_ACTIVITY_PAGES = 100;  // safety net: 10,000 activities
static const int PAGE_ATTEMPTS = 3;

// Keeps parsed pages out of the much smaller internal RAM, which TLS also needs.
struct PsramAllocator : ArduinoJson::Allocator {
  void* allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }
  void deallocate(void* p) override { heap_caps_free(p); }
  void* reallocate(void* p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM); }
};
static PsramAllocator psramAllocator;

bool refreshAccessToken() {
  if (!hasStravaCredentials()) {
    USBSerial.println("No Strava credentials - skipping token refresh");
    return false;
  }
  
  time_t now;
  time(&now);
  if (cachedAccessToken[0] != '\0' && tokenExpiresAt > 0 && now < (tokenExpiresAt - 300)) {
    USBSerial.println("Using cached access token");
    accessToken = String(cachedAccessToken);
    return true;
  }
  
  USBSerial.println("Refreshing Strava access token...");
  feedWatchdog();
  
  long expiresIn = 0;
  if (!stravaRefreshToken(CLIENT_ID, CLIENT_SECRET, REFRESH_TOKEN, sizeof(cachedAccessToken), accessToken,
                          expiresIn)) {
    return false;
  }

  strlcpy(cachedAccessToken, accessToken.c_str(), sizeof(cachedAccessToken));
  time(&now);
  tokenExpiresAt = now + expiresIn;

  USBSerial.println("[OK] Token refreshed and cached");
  return true;
}

void getTrackingPeriodTimestamps(long &afterTS, long &beforeTS) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    USBSerial.println("Failed to get time!");
    afterTS = 0;
    beforeTS = 0;
    return;
  }
  
  int year = timeinfo.tm_year + 1900;
  int month = timeinfo.tm_mon;
  int day = timeinfo.tm_mday;
  int wday = timeinfo.tm_wday;  // 0 = Sunday
  
  struct tm start = {0}, end = {0};
  
  switch (TRACK_PERIOD) {
    case TRACK_WEEKLY: {
      int daysSinceMonday = (wday == 0) ? 6 : wday - 1;
      
      start.tm_year = year - 1900;
      start.tm_mon = month;
      start.tm_mday = day - daysSinceMonday;
      start.tm_hour = 0;
      start.tm_min = 0;
      start.tm_sec = 0;
      
      end = start;
      end.tm_mday += 7;
      
      dashWeek = (timeinfo.tm_yday / 7) + 1;
      dashMonth = month + 1;
      dashYear = year;
      break;
    }
    
    case TRACK_MONTHLY: {
      start.tm_year = year - 1900;
      start.tm_mon = month;
      start.tm_mday = 1;
      
      end.tm_year = year - 1900;
      end.tm_mon = month + 1;
      end.tm_mday = 1;
      
      dashMonth = month + 1;
      dashYear = year;
      break;
    }
    
    default:
    case TRACK_YEARLY: {
      start.tm_year = year - 1900;
      start.tm_mon = 0;
      start.tm_mday = 1;
      
      end.tm_year = year - 1900 + 1;
      end.tm_mon = 0;
      end.tm_mday = 1;
      
      dashYear = year;
      break;
    }
  }
  
  // Whether summer time is on at that midnight is for mktime() to work out.
  start.tm_isdst = end.tm_isdst = -1;
  afterTS = mktime(&start);
  beforeTS = mktime(&end);
}

// Dates are kept as "2026-12-24"; formatDate() turns them into text for the screen.
String isoDate(const struct tm &day) {
  char text[11];
  strftime(text, sizeof(text), "%Y-%m-%d", &day);
  return text;
}

void clearTotals() {
  totals = Totals();
  yearLog = YearLog();
  totalsKey[0] = '\0';
  Preferences store;
  store.begin("totals", false);
  store.clear();
  store.end();
}

// Flash copy of the last complete totals, for after a restart or power cut.
void saveTotals() {
  JsonDocument doc;
  doc["key"] = totalsKey;
  totalsToJson(doc, totals, latest);
  doc["updated"] = lastUpdateDate;
  doc["title"] = lastTitle;
  doc["line"] = lastLine;
  doc["date"] = lastDateStr;
  doc["route"] = lastPolyline;
  
  Preferences store;
  store.begin("totals", false);
  // Before the totals, so that a lack of room costs the route rather than the year.
  if (yearLog.year) {
    const std::string days = packYearLog(yearLog);
    if (store.putBytes("days", days.data(), days.size()) != days.size()) {
      store.remove("days");
      USBSerial.println("Could not save the year's days");
    }
  }
  String json;
  serializeJson(doc, json);
  if (store.putBytes("data", json.c_str(), json.length()) != json.length()) {
    doc.remove("route");  // a very long route may not fit
    json = "";
    serializeJson(doc, json);
    if (store.putBytes("data", json.c_str(), json.length()) != json.length()) {
      USBSerial.println("Could not save the totals");
    }
  }
  store.end();
}

// RTC memory keeps the numbers through sleep but not the text and route, and
// nothing through a restart.
void loadTotals() {
  Preferences store;
  store.begin("totals", false);
  size_t length = store.getBytesLength("data");
  char *json = length ? (char *)ps_malloc(length) : nullptr;
  if (json) length = store.getBytes("data", json, length);
  std::string days(store.isKey("days") ? store.getBytesLength("days") : 0, '\0');
  if (!days.empty()) store.getBytes("days", &days[0], days.size());
  store.end();
  if (!json) return;
  
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, (const char *)json, length);
  free(json);
  const char *key = doc["key"] | "";
  if (error || !key[0] || (totalsKey[0] && strcmp(key, totalsKey) != 0)) return;
  
  strlcpy(totalsKey, key, sizeof(totalsKey));
  if (!totalsFromJson(doc, totals, latest)) lastStravaFetchEpoch = 0;  // saved by older firmware: fetch the rest now
  const bool yearly = atoi(totalsKey) == TRACK_YEARLY;
  if (yearly && !unpackYearLog(days, yearLog)) lastStravaFetchEpoch = 0;  // the same for the days
  lastUpdateDate = savedDate(doc["updated"] | "").c_str();
  lastTitle = doc["title"] | "";
  lastLine = doc["line"] | "";
  lastDateStr = doc["date"] | "";
  lastPolyline = doc["route"] | "";
}

// Reads every page of the period into summary. False unless all of them arrived.
bool readPeriodActivities(long afterTS, long beforeTS, PeriodSummary &summary, int &totalActivities) {
  int page = 0;
  JsonDocument doc(&psramAllocator);

  auto readPage = [&](int number) {
    feedWatchdog();
    page = number;
    return stravaReadActivities(accessToken, afterTS, beforeTS, ACTIVITIES_PER_PAGE, page, doc);
  };

  auto usePage = [&]() -> int {
    JsonArray arr = doc.as<JsonArray>();

    if (arr.size() == 0) {
      USBSerial.println("No more activities");
      return 0;
    }

    USBSerial.print("Page ");
    USBSerial.print(page);
    USBSerial.print(": ");
    USBSerial.print(arr.size());
    USBSerial.println(" activities");

    for (JsonObject act : arr) {
      totalActivities++;
      const Activity activity = activityFrom(act);

      if (totalActivities <= 3) {
        USBSerial.print("  Activity type: '");
        USBSerial.print(activity.type.c_str());
        USBSerial.print("' vs filter: '");
        USBSerial.print(SPORT_TYPE);
        USBSerial.println("'");
      }

      summary.add(activity, SPORT_TYPE.c_str());
    }

    if (page == MAX_ACTIVITY_PAGES) USBSerial.println("Reached the page safety limit");
    else delay(200);
    return arr.size();
  };

  return readAllPages(PAGE_ATTEMPTS, MAX_ACTIVITY_PAGES, readPage, usePage, [](int attempt) {
    USBSerial.println("Retrying the page...");
    delay(attempt * 2000);
    feedWatchdog();
  });
}

// Makes the fetched period the one on show, and saves it.
void keepPeriodSummary(PeriodSummary &summary, const char *key) {
  summary.finish();
  totals = summary.totals;
  strcpy(totalsKey, key);
  lastDateStr = summary.date.c_str();
  lastTitle = summary.name.c_str();
  lastLine = summary.hasLatest ? String(summary.latest.distance, 1) + " km  " +
                                     String(summary.latest.seconds / 3600.0f, 1) + "h  " + lastDateStr
                               : String();
  lastPolyline = summary.polyline.c_str();
  latest = summary.latest;
  yearLog = std::move(summary.days);
  
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    lastUpdateDate = isoDate(timeinfo);
    lastStravaFetchEpoch = mktime(&timeinfo);
  }
  saveTotals();
}

// The distance on each pair of shoes, for the layouts that show it. The last reading stays
// when this one fails or Strava was not asked for the permission.
void refreshShoes() {
  const Settings settings = settingsLoad();
  if (!yearlyLayout(settings.layout.c_str())) return;
  const std::vector<std::string> blocks = dashboardData(settings).blocks;
  if (std::find(blocks.begin(), blocks.end(), "shoes") == blocks.end()) return;
  const String shoes = stravaReadShoes(accessToken);
  if (shoes.length() > 0 && shoes != settings.shoes) settingsSaveShoes(shoes);
}

// Returns false, leaving the previous numbers in place, unless every page was read.
bool fetchStravaData() {
  if (!hasStravaCredentials()) {
    USBSerial.println("No Strava credentials - using placeholder data");
    totals = Totals();
    yearLog = YearLog();
    lastTitle = "No Strava";
    lastLine = "Configure in Stravaframe Setup app";
    lastPolyline = "";
    return true;
  }
  
  USBSerial.println("=== Fetching Strava Data ===");
  feedWatchdog();
  
  if (accessToken == "") {
    USBSerial.println("No access token");
    return false;
  }
  
  long afterTS, beforeTS;
  getTrackingPeriodTimestamps(afterTS, beforeTS);
  if (afterTS == 0) return false;
  
  char key[sizeof(totalsKey)];
  snprintf(key, sizeof(key), "%d:%ld:%s", TRACK_PERIOD, afterTS, SPORT_TYPE.c_str());
  if (strcmp(key, totalsKey) != 0) {
    clearTotals();
    lastTitle = lastLine = lastPolyline = lastDateStr = "";
    latest = Latest();
  }
  
  PeriodSummary summary;
  if (TRACK_PERIOD == TRACK_YEARLY) summary.days.year = dashYear;
  
  USBSerial.print("Tracking period: ");
  switch(TRACK_PERIOD) {
    case TRACK_WEEKLY: USBSerial.println("Weekly"); break;
    case TRACK_MONTHLY: USBSerial.println("Monthly"); break;
    default: USBSerial.println("Yearly"); break;
  }
  USBSerial.print("Filtering for sport type: ");
  USBSerial.print(SPORT_TYPE);
  if (SPORT_TYPE == SPORT_RIDE) USBSerial.print(" (+ all cycling variants)");
  USBSerial.println();
  
  int totalActivities = 0;
  if (!readPeriodActivities(afterTS, beforeTS, summary, totalActivities)) {
    USBSerial.println("Strava fetch failed - keeping the previous numbers");
    return false;
  }
  
  keepPeriodSummary(summary, key);
  refreshShoes();
  
  USBSerial.println("=== Strava Fetch Complete ===");
  USBSerial.print("Total activities fetched: "); USBSerial.println(totalActivities);
  USBSerial.print("Matching activities ("); USBSerial.print(SPORT_TYPE); USBSerial.print("): ");
  USBSerial.println(totals.count);
  USBSerial.print("Distance: "); USBSerial.print(totals.distance, 1); USBSerial.println(" km");
  USBSerial.print("Time: "); USBSerial.print(totals.hours, 1); USBSerial.println(" hours");
  
  if (totalActivities > 0 && totals.count == 0) {
    USBSerial.println("WARNING: Got activities but none matched sport type!");
    USBSerial.print("Check that SPORT_TYPE='");
    USBSerial.print(SPORT_TYPE);
    USBSerial.println("' matches Strava activity types exactly");
  }
  return true;
}

bool shouldFetchStrava() {
  if (lastStravaFetchEpoch == 0) return true;
  
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return true;
  
  time_t currentEpoch = mktime(&timeinfo);
  return intervalElapsed(lastStravaFetchEpoch, currentEpoch, REFRESH_HOURS);
}

size_t numbersHash() {
  const Settings settings = settingsLoad();
  const DashboardData data = dashboardData(settings);
  std::string shown = shownNumbers(data);
  if (yearlyLayout(settings.layout.c_str())) {
    shown += packYearLog(data.log) + data.lastDate;
    for (const Shoe &shoe : data.shoes) {
      shown += shoe.name + std::to_string(std::lround(shoe.km)) + "/" + std::to_string(std::lround(shoe.limit));
    }
  }
  return std::hash<std::string>{}(shown);
}

// ── Change #1: decide whether the display actually needs to be redrawn ────────
// Returns true  → data changed, must draw
// Returns false → nothing new, skip draw (unless forceRedraw is true)
bool dataHasChangedSinceLastDraw() {
  // Activity count changed
  if (lastDrawnActivitiesCount != totals.count) {
    USBSerial.print("[smart-redraw] Activity count changed (");
    USBSerial.print(lastDrawnActivitiesCount);
    USBSerial.print(" → ");
    USBSerial.print(totals.count);
    USBSerial.println(") → must draw");
    return true;
  }
  // Distance changed by ≥ 0.05 km (floating-point guard)
  if (fabsf(lastDrawnKmDone - totals.distance) >= 0.05f) {
    USBSerial.print("[smart-redraw] Distance changed (");
    USBSerial.print(lastDrawnKmDone, 1);
    USBSerial.print(" → ");
    USBSerial.print(totals.distance, 1);
    USBSerial.println(" km) → must draw");
    return true;
  }
  if (lastDrawnNumbers != numbersHash()) {
    USBSerial.println("[smart-redraw] Goal or chosen numbers changed → must draw");
    return true;
  }
  if (lastDrawnTitle != std::hash<std::string>{}(headerTitle())) {
    USBSerial.println("[smart-redraw] Title changed → must draw");
    return true;
  }
  if (lastDrawnDay != localDay(time(nullptr))) {
    USBSerial.println("[smart-redraw] New day, target line moved → must draw");
    return true;
  }
  USBSerial.println("[smart-redraw] Data unchanged → skipping display refresh");
  return false;
}

// Call this AFTER a successful draw to record the snapshot
void recordDrawnSnapshot() {
  lastDrawnKmDone          = totals.distance;
  lastDrawnActivitiesCount = totals.count;
  lastDrawnNumbers         = numbersHash();
  lastDrawnDay             = localDay(time(nullptr));
  lastDrawnTitle           = std::hash<std::string>{}(headerTitle());
}


// =============================================================================
// SECTION 16: MAIN DASHBOARD DISPLAY
// =============================================================================

// The latest activity's name as the header would show it, or "" without one.
String latestActivityName() {
  return lastDateStr.length() > 0 ? String(drawableText(lastTitle.c_str()).c_str()) : String();
}

std::string titleFor(const String &custom, const String &latestName, int period) {
  int year = dashYear, month = dashMonth, week = dashWeek;
  int fetched = -1;
  sscanf(totalsKey, "%d", &fetched);
  struct tm now;
  if (period != fetched && getLocalTime(&now, 0)) {  // the fetch only sets these for its own period
    year = now.tm_year + 1900;
    month = now.tm_mon + 1;
    week = now.tm_yday / 7 + 1;
  }
  return dashboardTitle(custom.c_str(), latestName.c_str(), period, year, month, week);
}

std::string headerTitle() {
  return titleFor(CUSTOM_TITLE, latestActivityName(), TRACK_PERIOD);
}

bool totalsMatch(const Settings &s) {
  int period;
  char sport[16];
  if (sscanf(totalsKey, "%d:%*ld:%15s", &period, sport) != 2) return true;  // nothing fetched yet
  return period == s.trackPeriod && s.sport == sport;
}

DashboardData dashboardData(const Settings &s) {
  DashboardData data;
  const bool match = totalsMatch(s);
  data.title = titleFor(s.title, match ? latestActivityName() : String(), s.trackPeriod);
  data.lowBattery = lowBatteryMode;
  data.sport = s.sport.c_str();
  data.miles = s.units == "mi";
  data.goalType = goalTypeFor(s.goalType.c_str(), data.sport);
  data.goal = data.goalType == "time" ? s.goalTime : data.goalType == "count" ? s.goalCount
            : data.goalType == "elevation" ? s.goalElev : s.goal;
  if (match) {
    data.totals = totals;
    data.latest = latest;
  }
  data.periodStats = parsePeriodStats(s.periodStats.c_str());
  data.latestStats = parseLatestStats(s.latestStats.c_str());
  const bool heatmap = s.layout == "heatmap";
  data.color = (heatmap ? s.heatColor : s.ledgerColor).c_str();
  data.blocks = heatmap ? parseStats(BLOCKS, HEAT_BLOCKS, s.heatBlock.c_str())
                        : parseStats(BLOCKS, LEDGER_BLOCKS, s.ledgerBlocks.c_str());
  if (match && yearLog.year) data.log = yearLog;
  struct tm now;
  if (getLocalTime(&now, 0)) {
    const PeriodDay today =
        periodDay(s.trackPeriod, now.tm_year + 1900, now.tm_mon + 1, now.tm_mday, now.tm_yday, now.tm_wday);
    data.target = today.share();
    data.daysLeft = today.left();
    if (!data.log.year) data.log.year = now.tm_year + 1900;
    if (data.log.year == now.tm_year + 1900) data.today = now.tm_yday;
  }
  if (!data.log.year) data.log.year = dashYear ? dashYear : 2026;  // the calendar needs some year
  JsonDocument shoes;
  if (yearlyLayout(s.layout.c_str()) && !deserializeJson(shoes, s.shoes.c_str())) {
    for (JsonObject shoe : shoes.as<JsonArray>()) {
      data.shoes.push_back({shoe["name"] | "Shoes", shoe["distance"].as<float>() / 1000,
                            (float)shoeLimit(s.shoeLimits.c_str(), shoe["id"] | "")});
    }
  }
  if (match) {
    data.date = formatDate(lastDateStr.c_str(), s.dateFormat.c_str());
    data.lastDate = lastDateStr.c_str();
    data.route = decodePolyline(lastPolyline.c_str());
  }
  data.note = match || lastDateStr.length() == 0 ? lastTitle.c_str() : "Not loaded yet";

  char status[40];
  data.statusColor = GxEPD_BLACK;
  if (lowBatteryMode) {
    snprintf(status, sizeof(status), "Battery: %.0f%%", batteryPercentage);
    data.statusColor = GxEPD_RED;
  } else if (isUsbConnected && !isCharging && batteryPercentage >= 100) {
    snprintf(status, sizeof(status), "Charged: 100%%");
    data.statusColor = GxEPD_GREEN;
  } else if (isUsbConnected && batteryPercentage == BATTERY_UNKNOWN) {
    snprintf(status, sizeof(status), "%s", isCharging ? "Charging" : "Plugged in");
  } else if (isUsbConnected) {
    snprintf(status, sizeof(status), "%s: %.0f%%", isCharging ? "Charging" : "Battery", batteryPercentage);
  } else {
    snprintf(status, sizeof(status), "Updated: %s",
             formatDate(lastUpdateDate.c_str(), s.dateFormat.c_str()).c_str());
  }
  data.status = status;
  return data;
}

void drawDashboard() {
  USBSerial.println("=== Drawing Dashboard ===");
  feedWatchdog();
  
  delay(1000);
  feedWatchdog();
  
  PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
  delay(500);
  
  float currentVoltage = PMU.getBattVoltage() / 1000.0;
  bool usbOK = PMU.isVbusIn();
  
  if (usbOK && currentVoltage < 3.5) {
    delay(2000);
    feedWatchdog();
    currentVoltage = PMU.getBattVoltage() / 1000.0;
    if (currentVoltage < 3.3) {
      USBSerial.println("Power unstable - skipping refresh");
      return;
    }
  }
  
  USBSerial.println("Reinitializing display hardware...");
  SPI.end();
  delay(100);
  SPI.begin(EPD_SCK, EPD_MISO, EPD_MOSI, EPD_CS);
  epd_deep_init();
  display.init(115200, true, 2, false);
  display.setRotation(2);
  delay(200);
  feedWatchdog();
  
  const Settings settings = settingsLoad();
  DashboardData data = dashboardData(settings);
  
  USBSerial.println("Starting display refresh...");
  USBSerial.flush();
  delay(200);
  
  esp_task_wdt_delete(NULL);
  
  display.setFullWindow();
  display.firstPage();
  
  do {
    feedWatchdog();
    dashboardDraw(display, data, settings.layout.c_str());
  } while (display.nextPage());
  
  epd_wait_busy();
  esp_task_wdt_add(NULL);
  feedWatchdog();
  delay(1000);
  yield();
  USBSerial.flush();
  delay(500);
  
  // ── Record snapshot so we can detect future changes ─────────────────────
  recordDrawnSnapshot();
  lastDrawnCharged = data.statusColor == GxEPD_GREEN;
  qrOnScreen = false;
  
  USBSerial.println("Dashboard update complete!");
}


// =============================================================================
// SECTION 17: HIGH-LEVEL UPDATE FUNCTIONS
// =============================================================================

bool fetchStravaDataWithValidation() {
  USBSerial.println("\n=== FETCHING & VALIDATING STRAVA DATA ===");
  
  USBSerial.println("Step 1: Connecting WiFi...");
  connectWiFi();
  
  if (WiFi.status() != WL_CONNECTED) {
    USBSerial.println("WiFi connection failed!");
    return false;
  }
  USBSerial.println("[OK] WiFi connected");
  delay(1000);
  feedWatchdog();
  
  USBSerial.println("Step 2: Syncing time...");
  initTime();
  delay(500);
  feedWatchdog();
  
  USBSerial.println("Step 3: Refreshing access token...");
  if (!refreshAccessToken()) {
    USBSerial.println("[FAIL] Token refresh failed!");
    disconnectWiFi();
    return false;
  }
  USBSerial.println("[OK] Access token refreshed");
  delay(500);
  feedWatchdog();
  
  USBSerial.println("Step 4: Fetching Strava activities...");
  bool fetched = fetchStravaData();
  delay(500);
  feedWatchdog();
  
  disconnectWiFi();
  if (!fetched) return false;
  
  USBSerial.println("Step 5: Validating results...");
  USBSerial.print("  Activities: "); USBSerial.println(totals.count);
  USBSerial.print("  Distance: "); USBSerial.print(totals.distance, 1); USBSerial.println(" km");
  USBSerial.print("  Time: "); USBSerial.print(totals.hours, 1); USBSerial.println(" hours");
  
  bool dataValid = (totals.distance >= 0 && totals.distance < 100000 &&
                    totals.hours >= 0 && totals.hours < 50000 &&
                    totals.count >= 0 && totals.count <= ACTIVITIES_PER_PAGE * MAX_ACTIVITY_PAGES);
  
  if (dataValid) USBSerial.println("[OK] Data validation passed!");
  else           USBSerial.println("[FAIL] Data validation failed - values out of range!");
  
  return dataValid;
}

bool updatePowerOk() {
  return PMU.isVbusIn() || PMU.getBatteryPercent() >= 40;
}

void checkForUpdate() {
  if (!otaEnabled()) return;
  connectWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    otaCheck(PMU.isVbusIn(), PMU.getBatteryPercent());
  }
  disconnectWiFi();
}

void runUpdateTrial() {
  if (!otaIsOnTrial()) return;
  updateTrialRunning = true;
  bool healthy = false;
  connectWiFi();
  if (WiFi.status() != WL_CONNECTED) {
    disconnectWiFi();
    connectWiFi();
  }
  if (WiFi.status() == WL_CONNECTED) {
    initTime();
    for (int i = 0; i < 3 && !healthy; i++) {
      if (i > 0) delay(5000);
      feedWatchdog();
      healthy = otaReachGitHub();
    }
  }
  disconnectWiFi();
  otaFinishTrial(healthy);
  updateTrialRunning = false;
}

// ── Change #1: forceRedraw bypasses the change-detection check ───────────────
void updateStravaAndDisplay(bool forceFetch, bool forceRedraw) {
  USBSerial.println("\n========== FULL UPDATE ==========");
  feedWatchdog();
  
  bool fetchFailed = false;
  
  if (forceFetch || shouldFetchStrava()) {
    fetchFailed = !fetchStravaDataWithValidation();
    
    if (fetchFailed) {
      USBSerial.println("WARNING: Could not fetch Strava data!");
    }
  } else {
    connectWiFi();
    if (WiFi.status() == WL_CONNECTED) {
      initTime();
      struct tm timeinfo;
      if (getLocalTime(&timeinfo)) {
        lastUpdateDate = isoDate(timeinfo);
        dashYear = timeinfo.tm_year + 1900;
      }
    }
    disconnectWiFi();
  }
  
  printBatteryStatus();
  
  // ── Change #1: skip draw if nothing changed (unless forced) ──────────────
  // After a failed fetch, a dashboard already on screen is better than a redraw.
  if (fetchFailed && lastDrawnActivitiesCount >= 0) {
    USBSerial.println(">>> Keeping the current screen <<<");
  } else if (forceRedraw || dataHasChangedSinceLastDraw()) {
    USBSerial.println("Drawing dashboard...");
    delay(500);
    feedWatchdog();
    drawDashboard();
    resetCrashCounter();
  } else {
    USBSerial.println(">>> No new data - skipping screen redraw <<<");
  }
  
  checkForUpdate();
  logWebMemory();
  lastUpdateEpoch = time(nullptr);
  
  USBSerial.println("========== UPDATE COMPLETE ==========\n");
}

// Convenience overload — existing callers that pass only 2 args still work
void updateStravaAndDisplay(bool forceFetch) {
  updateStravaAndDisplay(forceFetch, false);
}



// =============================================================================
// SECTION 18: SERIAL COMMAND HANDLER (diagnostics)
// =============================================================================

void handleSerialCommands() {
  while (USBSerial.available()) {
    char c = USBSerial.read();
    
    if (c == '\n' || c == '\r') {
      if (serialInputBuffer.length() > 0) {
        processSerialCommand(serialInputBuffer);
        serialInputBuffer = "";
      }
    } else {
      if (serialInputBuffer.length() < 2048) {
        serialInputBuffer += c;
      }
    }
  }
}

void processSerialCommand(String command) {
  command.trim();
  
  USBSerial.print("CMD[");
  USBSerial.print(command.length());
  USBSerial.print("]: ");
  // Settings data, such as from an old setup app, can hold secrets: never echo it.
  bool hasData = command.indexOf('{') >= 0 || command.indexOf('"') >= 0;
  if (hasData) {
    USBSerial.println("(data)");
  } else if (command.length() > 50) {
    USBSerial.print(command.substring(0, 50));
    USBSerial.println("...");
  } else {
    USBSerial.println(command);
  }
  
  // Anything that reboots or drops Wi-Fi mid-trial could roll back a good build.
  if (updateTrialRunning && command != "PING" && command != "OTA_STATUS") {
    USBSerial.println("BUSY");
    return;
  }
  
  if (command == "GO_SLEEP") {
    USBSerial.println("Sleep requested");
    USBSerial.println("OK");
    delay(100);
    sleepRequested = true;
  }
  else if (command == "RESTART") {
    USBSerial.println("OK");
    USBSerial.println("Restarting...");
    delay(500);
    ESP.restart();
  }
  else if (command == "OTA_STATUS") {
    otaPrintStatus(USBSerial);
  }
  else if (command == "OTA_CHECK") {
    otaCheckRequested = true;  // handled in loop(); connectWiFi() reads serial too
  }
  else if (command == "PING") {
    // No reply while an update downloads: download() does not read serial.
    USBSerial.println("PONG");
    USBSerial.println("STRAVAFRAME_V51");
  }
  else if (command.length() > 0) {
    USBSerial.print("Unknown command: ");
    USBSerial.println(hasData ? String("(data)") : command);
    USBSerial.println("ERROR");
  }
}

// Called by the settings page after a save.
void applySavedSettings(bool credentialsChanged) {
  loadConfiguration();
  
  if (credentialsChanged) {
    cachedAccessToken[0] = '\0';
    tokenExpiresAt = 0;
    clearTotals();  // may be another athlete now
    USBSerial.println("  - Token cache cleared");
  }
  
  // Changing config may change what data is shown — invalidate snapshot so
  // the next fetch always redraws
  lastDrawnKmDone          = -1.0;
  lastDrawnActivitiesCount = -1;
}

// The setup code goes only to the screen: never to serial or a web response.
void showSettingsScreen() {
  SPI.end();
  delay(100);
  SPI.begin(EPD_SCK, EPD_MISO, EPD_MOSI, EPD_CS);
  epd_deep_init();
  display.init(115200, true, 2, false);
  display.setRotation(2);
  feedWatchdog();
  
  String last = authHasPassword() ? String("Password is set") : "Code: " + authNewSetupCode();
  if (hotspotRunning()) {
    // The text column is too narrow for a "Wi-Fi: " label before the name.
    qrScreenShow("WIFI:T:WPA;S:" + hotspotSsid() + ";P:" + hotspotPassword() + ";;",
                 hotspotSsid(), "Pass: " + hotspotPassword(), last, "http://192.168.4.1");
  } else {
    const String url = "http://" + WiFi.localIP().toString();
    // The text column has no room for "http://" before the name, or "or" after the IP.
    qrScreenShow(url, "stravaframe.local or", url, last);
  }
  epd_wait_busy();
  
  // The dashboard is no longer on screen, so the next update must draw it.
  lastDrawnActivitiesCount = -1;
  qrOnScreen = true;
}

// =============================================================================
// SECTION 19: SLEEP & WAKE
// =============================================================================

void print_wakeup_reason() {
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  wasManualWake = false;
  
  USBSerial.println("\n========== WAKE UP REASON ==========");
  
  switch(wakeup_reason) {
    case ESP_SLEEP_WAKEUP_EXT0:
      USBSerial.println("Wakeup: USB connected! (GPIO 21 - PMU IRQ)");
      wasManualWake = false;
      
      delay(500);
      if (PMU.isVbusIn()) {
        USBSerial.println("  ✓ USB confirmed connected");
        USBSerial.println("  → Staying idle, waiting for serial commands");
      } else {
        USBSerial.println("  ⚠ USB not detected (false wake?)");
      }
      break;
      
    case ESP_SLEEP_WAKEUP_EXT1:
      if (wokenByKey()) {
        USBSerial.println("Wakeup: KEY button pressed");
      } else {
        USBSerial.println("Wakeup: BOOT button pressed");
        wasManualWake = true;
        USBSerial.println("  → Will fetch fresh Strava data");
      }
      break;
      
    case ESP_SLEEP_WAKEUP_TIMER:
      USBSerial.println("Wakeup: Timer expired (scheduled refresh)");
      USBSerial.println("  → Will fetch fresh Strava data");
      break;
      
    case ESP_SLEEP_WAKEUP_UNDEFINED:
      USBSerial.println("Wakeup: Power-on or Reset button");
      break;
      
    default:
      USBSerial.print("Wakeup: Unknown reason (");
      USBSerial.print(wakeup_reason);
      USBSerial.println(")");
      break;
  }
  
  USBSerial.println("====================================\n");
}

void go_to_deep_sleep() {
  USBSerial.println("\n========== ENTERING DEEP SLEEP ==========");
  
  bool usbNowConnected = PMU.isVbusIn();
  USBSerial.print("USB status before sleep: ");
  USBSerial.println(usbNowConnected ? "CONNECTED" : "DISCONNECTED");
  
  if (usbNowConnected) {
    USBSerial.println("WARNING: USB is connected - should not sleep!");
    USBSerial.println("Returning to loop() instead of sleeping...");
    return;
  }
  
  Settings s = settingsLoad();
  REFRESH_HOURS = s.refreshHours;
  bool hasConfig = s.ssid.length() > 0;
  
  uint64_t sleepDuration = sleepMicros(hasConfig, REFRESH_HOURS);
  if (!hasConfig) {
    USBSerial.println("Not configured - sleeping 1 week");
  } else {
    USBSerial.print("Sleeping for ");
    USBSerial.print(REFRESH_HOURS);
    USBSerial.println(" hours");
  }
  
  feedWatchdog();
  wifiOff();
  
  USBSerial.println("Configuring wake sources:");
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  
  esp_sleep_enable_timer_wakeup(sleepDuration);
  USBSerial.print("  ✓ Timer: ");
  USBSerial.print(REFRESH_HOURS);
  USBSerial.println(" hours");
  
  // A KEY that stays down would wake the frame again at once, for ever.
  for (unsigned long start = millis(); digitalRead(USER_BUTTON_PIN) == LOW && millis() - start < 3000;) {
    delay(10);
    feedWatchdog();
  }
  uint64_t button_mask = 1ULL << GPIO_NUM_0;
  USBSerial.println("  ✓ BOOT button (GPIO 0)");
  if (digitalRead(USER_BUTTON_PIN) == HIGH) {
    button_mask |= 1ULL << GPIO_NUM_4;
    // The pull-up must stay powered in sleep, or the pin floats low.
    rtc_gpio_pullup_en(GPIO_NUM_4);
    rtc_gpio_pulldown_dis(GPIO_NUM_4);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    USBSerial.println("  ✓ KEY button (GPIO 4)");
  } else {
    USBSerial.println("  ⚠ KEY is stuck down - not used as a wake source");
  }
  esp_sleep_enable_ext1_wakeup(button_mask, ESP_EXT1_WAKEUP_ANY_LOW);
  
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_21, 0);
  USBSerial.println("  ✓ USB connection (GPIO 21 - PMU IRQ)");
  
  pmu_prepare_for_esp32_sleep();
  
  USBSerial.println("Going to sleep NOW...");
  USBSerial.println("Wake triggers: Timer | BOOT or KEY button | USB plug-in");
  USBSerial.flush();
  
  digitalWrite(ACT_LED_PIN, LOW);
  esp_task_wdt_delete(NULL);
  
  delay(100);
  
  esp_deep_sleep_start();
}


// =============================================================================
// SECTION 20: ARDUINO SETUP
// =============================================================================

RTC_DATA_ATTR bool setupScreenDrawn = false;


// =============================================================================
// KEY BUTTON & SETTINGS PAGE
// =============================================================================

bool wokenByKey() {
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1 &&
         (esp_sleep_get_ext1_wakeup_status() & (1ULL << GPIO_NUM_4));
}

// Waits for KEY to come up. True if that was a short press; a long one forgets
// the secrets and restarts; false if KEY is stuck.
bool keyPressIsShort() {
  const unsigned long start = millis();
  unsigned long upSince = 0;
  unsigned long held = 0;
  while (upSince == 0 || millis() - upSince < 50) {  // debounce the release
    feedWatchdog();
    if (digitalRead(USER_BUTTON_PIN) == LOW) {
      upSince = 0;
      held = millis() - start;
      if (held >= KEY_STUCK_MS) {
        digitalWrite(ACT_LED_PIN, LOW);
        return false;
      }
      // Blinking says: held long enough, let go.
      if (held >= KEY_FORGET_MS) digitalWrite(ACT_LED_PIN, (held / 100) % 2);
    } else if (upSince == 0) {
      upSince = millis();
    }
    delay(10);
  }
  if (held < KEY_FORGET_MS) return true;

  USBSerial.println("KEY held: forgetting passwords and Strava secrets");
  const bool passwordForgotten = authForget();
  // The blink says it worked, so it is left out if something is still saved.
  if (settingsForgetSecrets() && passwordForgotten) {
    blinkLED(10);
  } else {
    USBSerial.println("ERROR: Could not forget all the secrets");
  }
  ESP.restart();
  return false;
}

// The page on the home network, or on the frame's own hotspot if no network is
// saved or the saved one cannot be joined.
void openSettings() {
  if (updateTrialRunning) return;
  hotspotSavedAt = 0;
  loadConfiguration();
  connectWiFi();
  if (WIFI_SSID.length() == 0 || WiFi.status() != WL_CONNECTED) {
    if (!hotspotRunning()) wifiOff();
    hotspotStart();
    if (!hotspotRunning()) return;
  }
  webStart();
  showSettingsScreen();
  settingsPageOpen = true;
  settingsOpenedAt = millis();
}

// For a frame that is not set up: the "press KEY" screen if the page cannot open.
void openSetup() {
  openSettings();
  if (!settingsPageOpen) drawSetupScreen();
}

// A network sent from the page. Blocks for up to 20 s.
void changeWifi(const String &ssid, const String &password) {
  const bool fromHotspot = hotspotRunning();
  hotspotSavedAt = 0;
  if (!fromHotspot) wifiOff();  // the server comes back with the network
  const bool ok = wifiTryAndSave(ssid, password);
  webSetWifiResult(ok);
  if (!ok) return;  // serveSettingsPage() rejoins the old network
  loadConfiguration();
  if (fromHotspot) {
    hotspotSavedAt = millis();
  } else if (settingsPageOpen) {
    webStart();
    showSettingsScreen();  // the address on the screen has changed
  }
}

// The new network is saved and the phone has had its answer: move over to it.
void leaveHotspot() {
  hotspotSavedAt = 0;
  webStop();
  hotspotStop();
  webStart();
  showSettingsScreen();
  settingsPageOpen = true;
  settingsOpenedAt = millis();
}

// After 10 minutes: replace the QR code if it is still up, and sleep if on battery.
void closeSettings() {
  settingsPageOpen = false;
  if (!onUsbPower()) wifiOff();
  loadConfiguration();
  if (qrOnScreen) {
    if (WIFI_SSID.length() > 0 && hasStravaCredentials()) {
      updateStravaAndDisplay(true, true);
    } else {
      drawSetupScreen();
      setupScreenDrawn = true;
    }
  }
  if (!onUsbPower()) {
    setupScreenDrawn = false;
    go_to_deep_sleep();
  }
}


void setup() {
  initWatchdog();  // first, so an early hang in a trial build resets and rolls back
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  
  // KEY first, so the hold is timed from the press that woke the frame.
  pinMode(ACT_LED_PIN, OUTPUT);
  rtc_gpio_hold_dis(GPIO_NUM_4);  // left held by the button wake-up
  rtc_gpio_deinit(GPIO_NUM_4);
  pinMode(USER_BUTTON_PIN, INPUT_PULLUP);
  delay(5);
  const bool keyWake = wokenByKey();
  const bool keyShortPress = keyWake && keyPressIsShort();
  
  Wire.begin(PMU_SDA, PMU_SCL);
  delay(50);
  
  if (PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL)) {
    PMU.setVbusCurrentLimit(XPOWERS_AXP2101_VBUS_CUR_LIM_2000MA);
    PMU.disableVbusVoltageMeasure();
    PMU.disableSleep();
  }
  
  initUSBComposite();
  
  delay(2000);
  
  loadConfiguration();
  
  pinMode(EPD_RST, OUTPUT);
  pinMode(EPD_BUSY, INPUT);
  pinMode(EPD_DC, OUTPUT);
  pinMode(EPD_CS, OUTPUT);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  pinMode(PWR_BUTTON_PIN, INPUT_PULLUP);
  
  digitalWrite(ACT_LED_PIN, LOW);
  digitalWrite(EPD_RST, HIGH);
  digitalWrite(EPD_DC, LOW);
  digitalWrite(EPD_CS, HIGH);
  
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  USBSerial.println("\n======================================================================");
  USBSerial.println("              STRAVAFRAME V5.1 - Smart Refresh + Cycling");
  USBSerial.println("              Board identifies as: Stravaframe (CDC+HID)");
  USBSerial.println("======================================================================");
  USBSerial.print("Configured: "); USBSerial.println(isConfigured ? "YES" : "NO");
  USBSerial.print("Boot count: "); USBSerial.println(bootCount);
  USBSerial.print("USB Composite: "); USBSerial.println(usbCompositeStarted ? "ACTIVE" : "FAILED");
  USBSerial.print("[OK] Watchdog enabled: ");
  USBSerial.print(WATCHDOG_TIMEOUT_SECONDS);
  USBSerial.println("s timeout");
  
  runUpdateTrial();
  
  USBSerial.println("Checking factory reset...");
  if (checkFactoryReset()) {
    setupScreenDrawn = false;
  }
  USBSerial.println("[OK] No factory reset");
  
  USBSerial.println("Checking crash loop...");
  if (checkCrashLoop()) {
    enterSafeMode();
  }
  USBSerial.println("[OK] No crash loop");
  
  USBSerial.println("Initializing PMU IRQ...");
  pmu_irq_init();
  USBSerial.println("[OK] PMU IRQ ready");
  
  delay(900);
  USBSerial.println("Verifying PMU...");
  if (!PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL)) {
    USBSerial.println("PMU init failed!");
  } else {
    USBSerial.println("[OK] PMU verified");
  }
  
  print_wakeup_reason();
  
  USBSerial.println("Configuring PMU for awake state...");
  pmu_configure_awake();
  USBSerial.println("[OK] PMU configured");
  
  USBSerial.println("PMU stabilization (2s)...");
  delay(2000);
  feedWatchdog();
  printBatteryStatus();
  
  bool usbConnected = PMU.isVbusIn();
  USBSerial.print("USB Status: ");
  USBSerial.println(usbConnected ? "CONNECTED" : "DISCONNECTED");
  
  USBSerial.println("Initializing display...");
  SPI.begin(EPD_SCK, EPD_MISO, EPD_MOSI, EPD_CS);
  epd_deep_init();
  display.init(115200, true, 2, false);
  display.setRotation(2);
  USBSerial.println("[OK] Display ready");
  
  loadTotals();
  
  // ===== MAIN LOGIC =====
  
  bool hasWifi  = (WIFI_SSID.length() > 0);
  bool hasStrava = hasStravaCredentials();
  bool fullyConfigured = hasWifi && hasStrava;
  
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  bool isUsbWake    = (wakeup_reason == ESP_SLEEP_WAKEUP_EXT0);
  bool isTimerWake  = (wakeup_reason == ESP_SLEEP_WAKEUP_TIMER);
  bool isButtonWake = (wakeup_reason == ESP_SLEEP_WAKEUP_EXT1) && !keyWake;
  bool isPowerOn    = (wakeup_reason == ESP_SLEEP_WAKEUP_UNDEFINED);
  
  USBSerial.print("Has WiFi: ");    USBSerial.println(hasWifi       ? "YES" : "NO");
  USBSerial.print("Has Strava: "); USBSerial.println(hasStrava      ? "YES" : "NO");
  USBSerial.print("Fully Configured: "); USBSerial.println(fullyConfigured ? "YES" : "NO");
  USBSerial.print("Wake Type: ");
  if (isUsbWake)    USBSerial.println("USB");
  else if (isTimerWake)  USBSerial.println("TIMER");
  else if (isButtonWake) USBSerial.println("BUTTON");
  else if (keyWake)      USBSerial.println("KEY");
  else if (isPowerOn)    USBSerial.println("POWER-ON");
  else                   USBSerial.println("UNKNOWN");
  
  if (keyWake) {
    if (keyShortPress) openSettings();
    // No page (no Wi-Fi, or a stuck key): the screen is unchanged, so on battery just sleep.
    if (!settingsPageOpen && !onUsbPower()) go_to_deep_sleep();
    
  } else if (!fullyConfigured) {
    USBSerial.println("\n>>> SETUP REQUIRED <<<");
    
    // The weekly timer wake on battery leaves the "press KEY" screen as it is.
    if (!isTimerWake || usbConnected) openSetup();
    
    if (usbConnected || settingsPageOpen) {
      USBSerial.println("\n>>> Staying awake for setup <<<");
    } else {
      USBSerial.println("\n>>> ON BATTERY - Going to sleep <<<");
      setupScreenDrawn = false;
      go_to_deep_sleep();
    }
    
  } else {
    USBSerial.println("\n>>> FULLY CONFIGURED <<<");
    
    const Wake wake = isUsbWake ? Wake::Usb : isTimerWake ? Wake::Timer : isButtonWake ? Wake::Boot
                      : isPowerOn ? Wake::PowerOn : Wake::Other;
    const UpdatePlan plan = planWakeUpdate(wake, bootCount, wasManualWake);
    
    if (isUsbWake)         USBSerial.println("USB wake - staying idle, NOT fetching data");
    else if (isButtonWake) USBSerial.println("Button wake - fetching fresh data (forced redraw)");
    else if (isTimerWake)  USBSerial.println("Timer wake - fetching scheduled update");
    else if (isPowerOn || bootCount == 1) USBSerial.println("First boot or power-on - fetching initial data");
    else                   USBSerial.println("Unknown wake - fetching data to be safe");
    
    if (plan.update) {
      if (wasManualWake) {
        USBSerial.println("Manual wake - stabilizing...");
        for (int i = 3; i > 0; i--) {
          USBSerial.print(i); USBSerial.println("...");
          delay(1000);
          feedWatchdog();
        }
        blinkLED(3);
      }
      
      updateStravaAndDisplay(plan.forceFetch, plan.redraw);
      blinkLED(2);
    } else {
      USBSerial.println("Skipping update - dashboard already current");
    }
    
    usbConnected = PMU.isVbusIn();
    
    if (usbConnected) {
      USBSerial.println("\n>>> USB CONNECTED - Staying awake for editing <<<");
    } else {
      USBSerial.println("\n>>> ON BATTERY - Going to sleep <<<");
      go_to_deep_sleep();
    }
  }
  
  bootCount++;
}


// =============================================================================
// SECTION 21: ARDUINO LOOP (runs when USB connected)
// =============================================================================

void loop() {
  static unsigned long lastBatteryCheck = 0;
  static unsigned long lastUsbCheck = 0;
  static UsbMonitor usb;
  static ChargeMonitor charge;
  
  feedWatchdog();
  
  unsigned long currentMillis = millis();
  
  // ── Foolproof USB detection (unchanged from v4) ───────────────────────────
  if (currentMillis - lastUsbCheck >= 1000) {
    lastUsbCheck = currentMillis;
    
    PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
    delay(50);
    bool pmuSaysConnected = PMU.isVbusIn();
    bool serialWorks      = (bool)USBSerial;
    bool usbActuallyConnected = pmuSaysConnected || serialWorks;
    
    const int missed = usb.misses;
    const bool unplugged = usb.check(usbActuallyConnected, settingsPageOpen);

    if (usb.misses > 0) {
      USBSerial.print("⚠️  USB disconnect check ");
      USBSerial.print(usb.misses);
      USBSerial.print("/10 (PMU: ");
      USBSerial.print(pmuSaysConnected ? "ON" : "OFF");
      USBSerial.print(", USBSerial: ");
      USBSerial.print(serialWorks ? "WORKS" : "DEAD");
      USBSerial.println(")");
      
      if (unplugged) {
        USBSerial.println("\n╔════════════════════════════════════════════╗");
        USBSerial.println("║  USB CONFIRMED DISCONNECTED (10 checks)   ║");
        USBSerial.println("║  Going to sleep...                        ║");
        USBSerial.println("╚════════════════════════════════════════════╝\n");
        delay(500);
        go_to_deep_sleep();
        return;
      }
      
    } else if (usbActuallyConnected && missed > 0) {
      USBSerial.print("[Stravaframe] USB reconnected (was at ");
      USBSerial.print(missed);
      USBSerial.println("/10) - staying awake");
    }
  }
  
  handleSerialCommands();
  if (usb.misses == 0) serveSettingsPage();
  String newSsid, newPassword;
  if (webTakeWifiRequest(newSsid, newPassword)) changeWifi(newSsid, newPassword);
  if (hotspotSavedAt != 0 && hotspotRunning() && millis() - hotspotSavedAt >= HOTSPOT_LINGER_MS) {
    leaveHotspot();
  }
  if (otaCheckRequested) {
    otaCheckRequested = false;
    checkForUpdate();
    logWebMemory();
  }
  // A redraw would fetch from Strava, which would end the hotspot.
  if (usb.misses == 0 && webTakeRefreshRequest() && !hotspotRunning() && WIFI_SSID.length() > 0 &&
      hasStravaCredentials()) {
    // On battery the page stays open, so disconnectWiFi() keeps serving it until it times out.
    if (onUsbPower()) settingsPageOpen = false;
    updateStravaAndDisplay(true, true);
  }
  
  // On USB the hotspot stays; its 10 minutes start when the cable is pulled.
  if (hotspotRunning() && onUsbPower()) settingsOpenedAt = millis();
  if (settingsPageOpen && millis() - settingsOpenedAt >= SETTINGS_PAGE_MS) {
    closeSettings();
  }
  
  // While plugged in there is no timer wake, so the scheduled update happens here.
  if (usb.misses == 0 && !settingsPageOpen && !hotspotRunning() &&
      intervalElapsed(lastUpdateEpoch, time(nullptr), REFRESH_HOURS) &&
      WIFI_SSID.length() > 0 && hasStravaCredentials()) {
    USBSerial.println("\n>>> Scheduled update while plugged in <<<");
    updateStravaAndDisplay(true, false);
  }
  
  if (sleepRequested) {
    sleepRequested = false;
    
    PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
    delay(50);
    bool pmuSaysConnected = PMU.isVbusIn();
    bool serialWorks      = (bool)USBSerial;
    
    if (!pmuSaysConnected && !serialWorks) {
      USBSerial.println("\n>>> Executing requested sleep (USB verified off) <<<");
      delay(200);
      go_to_deep_sleep();
      return;
    } else {
      USBSerial.println("⚠️  Sleep requested but USB still connected - STAYING AWAKE");
      USBSerial.print("    PMU: ");
      USBSerial.print(pmuSaysConnected ? "CONNECTED" : "DISCONNECTED");
      USBSerial.print(", USBSerial: ");
      USBSerial.println(serialWorks ? "WORKS" : "DEAD");
    }
  }
  
  // ── BOOT BUTTON: manual refresh (always forces redraw) ──────────────────
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    USBSerial.println("\n>>> BOOT BUTTON - MANUAL REFRESH <<<");
    while (digitalRead(BOOT_BUTTON_PIN) == LOW) { delay(10); feedWatchdog(); }
    blinkLED(2);
    
    loadConfiguration();
    bool hasWifi   = (WIFI_SSID.length() > 0);
    bool hasStrava = hasStravaCredentials();
    
    if (hasWifi && hasStrava) {
      USBSerial.println("Fetching fresh Strava data (forced redraw)...");
      settingsPageOpen = false;  // the dashboard replaces the QR screen
      updateStravaAndDisplay(true, true);  // forceFetch=true, forceRedraw=true
      
      PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_SDA, PMU_SCL);
      delay(50);
      bool pmuSaysConnected = PMU.isVbusIn();
      bool serialWorks      = (bool)USBSerial;
      
      if (!pmuSaysConnected && !serialWorks) {
        USBSerial.println(">>> On battery - sleeping <<<");
        go_to_deep_sleep();
        return;
      } else {
        USBSerial.println(">>> USB connected - staying awake <<<");
      }
    } else {
      openSetup();
    }
  }
  
  // ── KEY BUTTON: settings page ────────────────────────────────────────────
  // A press counts only after KEY has been seen up, so a stuck pin does nothing.
  static bool keyWasUp = false;
  if (digitalRead(USER_BUTTON_PIN) == HIGH) {
    keyWasUp = true;
  } else if (keyWasUp) {
    keyWasUp = false;
    if (keyPressIsShort()) openSettings();
  }
  
  // LED indicator - slow blink while ready for commands
  digitalWrite(ACT_LED_PIN, ((currentMillis / 1000) % 2) ? HIGH : LOW);
  
  // Battery check every 30 seconds
  if (currentMillis - lastBatteryCheck >= 30000) {
    printBatteryStatus();
    lastBatteryCheck = currentMillis;
    
    const bool dashboardShown = lastDrawnActivitiesCount >= 0 && !settingsPageOpen && !hotspotRunning();
    if (usb.misses == 0 && dashboardShown && charge.check(chargeDone, lastDrawnCharged)) {
      USBSerial.println("\n>>> Charging complete <<<");
      drawDashboard();
    }
  }
  
  delay(webRunning() ? 10 : 100);
}
