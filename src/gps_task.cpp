#include <Arduino.h>
#include <TinyGPSPlus.h>
#include "config.h"
#include "shared_data.h"

TinyGPSPlus gps;

void gps_task(void* pvParameters) {
  Serial.println("[GPS] Task started on Core 0");

  Serial2.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("[GPS] ✅ UART2 ready");

  GPS_Data_t data;

  while(true) {
    // Feed all available bytes to TinyGPS++
    while(Serial2.available()) {
      gps.encode(Serial2.read());
    }

    if(gps.location.isUpdated()) {
      data.lat       = gps.location.lat();
      data.lng       = gps.location.lng();
      data.speed_gps = gps.speed.kmph();
      data.altitude  = gps.altitude.meters();
      data.valid     = gps.location.isValid();
      data.timestamp = millis();

      Serial.printf("[GPS] lat:%.6f lng:%.6f spd:%.1f\n",
                    data.lat, data.lng, data.speed_gps);

      xQueueSend(gps_q, &data, pdMS_TO_TICKS(10));
      xEventGroupSetBits(sys_events, GPS_FIX_BIT);
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}