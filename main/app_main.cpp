#include <cstdio>
#include <string>
#include <memory>
#include <utility>
#include <chrono>
#include <thread>

extern "C" {
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_log.h"
}

static const char* TAG = "APP";

class PeriodicPrinter {
 public:
  explicit PeriodicPrinter(uint32_t period_ms) : period_ms_(period_ms) {}
  void run() {
    uint32_t counter = 0;
    while (true) {
      std::printf("tick %lu\n", static_cast<unsigned long>(counter++));
      vTaskDelay(pdMS_TO_TICKS(period_ms_));
    }
  }
 private:
  uint32_t period_ms_;
};

extern "C" void app_main(void) {
#if CONFIG_APP_TEMPLATE_HELLO
  esp_chip_info_t chip_info;
  esp_chip_info(&chip_info);
  uint32_t flash_size = 0;
  esp_flash_get_size(NULL, &flash_size);

  ESP_LOGI(TAG, "Hello from ESP32-S3 C++ template!");
  ESP_LOGI(TAG, "Cores: %d, WiFi: %s, BLE: %s",
           chip_info.cores,
           (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "Yes" : "No",
           (chip_info.features & CHIP_FEATURE_BLE) ? "Yes" : "No");
  ESP_LOGI(TAG, "Flash size: %lu MB", (unsigned long)(flash_size / (1024 * 1024)));
#endif

  // ====== ここから「1行目のコーディング」開始！ ======
  // 例: C++クラスで周期処理
  PeriodicPrinter printer(CONFIG_APP_TICK_PERIOD_MS);
  printer.run();
}
