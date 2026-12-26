#include "qr_screen.h"

#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <esp_task_wdt.h>
#include <qrcode.h>

#include "display.h"

static const int QR_LEFT = 40;
static const int QR_BOX = 360;

static void drawModules(esp_qrcode_handle_t code) {
  int size = esp_qrcode_get_size(code);
  int module = QR_BOX / size;
  int left = QR_LEFT + (QR_BOX - size * module) / 2;
  int top = (display.height() - size * module) / 2;
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      if (esp_qrcode_get_module(code, x, y)) {
        display.fillRect(left + x * module, top + y * module, module, module, GxEPD_BLACK);
      }
    }
  }
}

static void printAt(const GFXfont *font, int y, const String &text) {
  display.setFont(font);
  display.setCursor(440, y);
  display.print(text);
}

void qrScreenShow(const String &qrText, const String &line1, const String &line2, const String &line3,
                  const String &line4) {
  esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
  config.display_func = drawModules;
  config.qrcode_ecc_level = ESP_QRCODE_ECC_MED;

  display.setFullWindow();
  display.firstPage();
  do {
    esp_task_wdt_reset();
    display.fillScreen(GxEPD_WHITE);
    esp_qrcode_generate(&config, qrText.c_str());
    display.setTextColor(GxEPD_BLACK);
    printAt(&FreeSansBold18pt7b, 180, line1);
    printAt(&FreeSans18pt7b, 240, line2);
    printAt(&FreeSansBold24pt7b, 330, line3);
    printAt(&FreeSans18pt7b, 390, line4);
  } while (display.nextPage());
  esp_task_wdt_reset();
}
