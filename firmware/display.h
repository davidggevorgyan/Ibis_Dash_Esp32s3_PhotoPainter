#pragma once
#include <GxEPD2_7C.h>

static const int EPD_BUSY = 13;
static const int EPD_RST  = 12;
static const int EPD_DC   = 8;
static const int EPD_CS   = 9;
static const int EPD_SCK  = 10;
static const int EPD_MOSI = 11;
static const int EPD_MISO = -1;

// Quarter-height buffer to save RAM: every firstPage()/nextPage() body runs
// four times per refresh, so it must only draw.
using EpdDisplay = GxEPD2_7C<GxEPD2_730c_GDEP073E01, GxEPD2_730c_GDEP073E01::HEIGHT / 4>;
extern EpdDisplay display;
