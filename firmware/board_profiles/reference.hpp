#pragma once
#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32
inline constexpr int LED_GPIO = RHEINTURM_LED_GPIO;
inline constexpr int FLASH_MIB = 4;
inline constexpr bool RMT_DMA = false;
#elif CONFIG_IDF_TARGET_ESP32S3
// Vorläufiger Entwicklungsvertrag, kein bestätigtes Produktionsboard.
inline constexpr int LED_GPIO = 48;
inline constexpr int FLASH_MIB = 8;
inline constexpr bool RMT_DMA = true;
#else
#error Unsupported Rheinturm board
#endif
