#include <Arduino.h>
#include "config.h"
#include "shared_data.h"

void ota_task(void* pvParameters) {
  Serial.println("[OTA] Task started on Core 1");

  while(true) {
    // Wait for OTA trigger from Pi 5
    EventBits_t bits = xEventGroupWaitBits(
      sys_events,
      OTA_READY_BIT,
      pdTRUE,    // clear bit after reading
      pdFALSE,
      pdMS_TO_TICKS(30000) // check every 30s
    );

    if(bits & OTA_READY_BIT) {
      Serial.println("[OTA] 🔄 Update triggered!");
      // TODO: esp_https_ota() from Pi 5
      // Will implement when Wi-Fi + Pi 5 are ready
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}