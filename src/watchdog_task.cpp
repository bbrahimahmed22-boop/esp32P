#include <Arduino.h>
#include "config.h"
#include "shared_data.h"

void watchdog_task(void* pvParameters) {
  Serial.println("[WDG] Watchdog started on Core 0");

  while(true) {
    Serial.printf("[WDG] Heap: %d bytes | Uptime: %lus\n",
                  esp_get_free_heap_size(),
                  millis() / 1000);
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}