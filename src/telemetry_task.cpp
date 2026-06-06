#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"
#include "shared_data.h"

// Simple serial print for now
// MQTT via SIM800L comes next step

void telemetry_task(void* pvParameters) {
  Serial.println("[TEL] Task started on Core 1");

  OBD_Data_t obd;
  GPS_Data_t gps;
  NFC_Data_t nfc;
  DTC_Data_t dtc;

  while(true) {
    bool has_data = false;

    // Read OBD data
    if(xQueueReceive(telemetry_q, &obd, pdMS_TO_TICKS(100)) == pdTRUE) {
      has_data = true;
    }

    // Read GPS data
    if(xQueueReceive(gps_q, &gps, pdMS_TO_TICKS(50)) == pdTRUE) {
      has_data = true;
    }

    // Check DTC alerts
    if(xQueueReceive(dtc_q, &dtc, pdMS_TO_TICKS(10)) == pdTRUE) {
      Serial.printf("[TEL] ⚠ DTC alert: %d codes\n", dtc.count);
    }

    if(has_data) {
      // Build JSON — same structure as EOBD CSV columns
      JsonDocument doc;
      doc["device_id"]    = DEVICE_ID;
      doc["ts"]           = millis();
      doc["rpm"]          = obd.rpm;
      doc["speed"]        = obd.speed;
      doc["coolant_temp"] = obd.coolant_temp;
      doc["intake_temp"]  = obd.intake_temp;
      doc["throttle"]     = obd.throttle_pos;
      doc["engine_load"]  = obd.engine_load;
      doc["voltage"]      = obd.voltage;
      doc["engine_on"]    = obd.engine_on;

      // Add GPS if valid
      if(gps.valid) {
        doc["lat"] = gps.lat;
        doc["lng"] = gps.lng;
        doc["gps_speed"] = gps.speed_gps;
      }

      // Add DTCs if any
      if(dtc.count > 0) {
        JsonArray arr = doc["dtcs"].to<JsonArray>();
        for(int i = 0; i < dtc.count; i++) {
          arr.add(dtc.codes[i]);
        }
      }

      // Print JSON to serial (Pi 5 reads this for now)
      char buf[512];
      serializeJson(doc, buf, sizeof(buf));
      Serial.println(buf);

      // TODO next step: publish via MQTT over SIM800L
    }

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}
