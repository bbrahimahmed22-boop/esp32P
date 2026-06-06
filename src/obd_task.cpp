#include <Arduino.h>
#include <driver/twai.h>
#include "config.h"
#include "shared_data.h"

// ─────────────────────────────────────────────
// Send ONE OBD-II PID request via CAN (TWAI)
// Equivalent to EOBD's send_command("010C")
// ─────────────────────────────────────────────
bool obd_send_pid(uint8_t mode, uint8_t pid) {
  twai_message_t msg;
  msg.identifier     = OBD_REQUEST_ID;  // 0x7DF
  msg.extd           = 0;
  msg.data_length_code = 8;

  // OBD-II frame: [length, mode, PID, 0x55 padding...]
  msg.data[0] = 0x02;   // 2 bytes follow
  msg.data[1] = mode;   // 0x01 = live data
  msg.data[2] = pid;    // e.g. 0x0C = RPM
  for(int i = 3; i < 8; i++) msg.data[i] = 0x55; // padding

  return twai_transmit(&msg, pdMS_TO_TICKS(100)) == ESP_OK;
}

// ─────────────────────────────────────────────
// Read CAN response + decode value
// Equivalent to EOBD's parse_response()
// ─────────────────────────────────────────────
bool obd_read_response(uint8_t expected_pid, float* out_value) {
  twai_message_t msg;
  uint32_t deadline = millis() + 200; // 200ms timeout

  while(millis() < deadline) {
    if(twai_receive(&msg, pdMS_TO_TICKS(50)) == ESP_OK) {
      // Check it's an ECU reply (0x7E8) with correct mode+PID
      if(msg.identifier == OBD_REPLY_ID &&
         msg.data[1] == 0x41 &&          // 0x40 + mode 01
         msg.data[2] == expected_pid) {

        uint8_t A = msg.data[3];
        uint8_t B = msg.data[4];

        // Decode exactly like EOBD parse_response()
        switch(expected_pid) {
          case PID_RPM:
            // Formula: (A*256 + B) / 4
            *out_value = ((A * 256) + B) / 4.0f;
            break;
          case PID_SPEED:
            // Formula: A
            *out_value = A;
            break;
          case PID_COOLANT_TEMP:
          case PID_INTAKE_TEMP:
          case PID_OIL_TEMP:
            // Formula: A - 40
            *out_value = A - 40.0f;
            break;
          case PID_THROTTLE:
          case PID_ENGINE_LOAD:
          case PID_FUEL_LEVEL:
            // Formula: A * 100/255
            *out_value = A * (100.0f / 255.0f);
            break;
          case PID_INTAKE_PRESS:
            // Formula: A (kPa)
            *out_value = A;
            break;
          case PID_VOLTAGE:
            // Formula: (A*256 + B) * 0.001
            *out_value = ((A * 256) + B) * 0.001f;
            break;
          default:
            *out_value = A;
            break;
        }
        return true;
      }
    }
  }
  return false; // timeout — no response
}

// ─────────────────────────────────────────────
// Read DTCs (Mode 03) — like EOBD read_dtcs_standard()
// ─────────────────────────────────────────────
bool obd_read_dtcs(DTC_Data_t* dtcs) {
  twai_message_t msg;
  dtcs->count = 0;
  dtcs->timestamp = millis();

  // Send Mode 03 request
  msg.identifier = OBD_REQUEST_ID;
  msg.extd = 0;
  msg.data_length_code = 8;
  msg.data[0] = 0x01;
  msg.data[1] = OBD_MODE_03;
  for(int i = 2; i < 8; i++) msg.data[i] = 0x55;

  if(twai_transmit(&msg, pdMS_TO_TICKS(100)) != ESP_OK) return false;

  // Read response frames
  uint32_t deadline = millis() + 500;
  while(millis() < deadline && dtcs->count < 10) {
    if(twai_receive(&msg, pdMS_TO_TICKS(100)) == ESP_OK) {
      if(msg.identifier == OBD_REPLY_ID && msg.data[1] == 0x43) {
        int num_dtcs = msg.data[2];
        for(int i = 0; i < num_dtcs && dtcs->count < 10; i++) {
          uint8_t b1 = msg.data[3 + i*2];
          uint8_t b2 = msg.data[4 + i*2];
          if(b1 == 0 && b2 == 0) continue;

          // Decode DTC like EOBD decode_dtc()
          const char* prefix[] = {"P0","P1","P2","P3",
                                   "C0","C1","C2","C3",
                                   "B0","B1","B2","B3",
                                   "U0","U1","U2","U3"};
          int idx = (b1 >> 4) & 0x0F;
          snprintf(dtcs->codes[dtcs->count], 8, "%s%X%X%X",
                   prefix[idx], b1 & 0x0F,
                   (b2 >> 4) & 0x0F, b2 & 0x0F);
          dtcs->count++;
        }
      }
    }
  }
  return true;
}

// ─────────────────────────────────────────────
// OBD TASK — polls all PIDs like EOBD logging loop
// ─────────────────────────────────────────────
void obd_task(void* pvParameters) {
  Serial.println("[OBD] Task started on Core 0");

  // Init TWAI (CAN) driver
  twai_general_config_t g_config =
    TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t  t_config = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t  f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if(twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
    Serial.println("[OBD] ❌ TWAI install failed!");
    vTaskDelete(NULL);
  }
  if(twai_start() != ESP_OK) {
    Serial.println("[OBD] ❌ TWAI start failed!");
    vTaskDelete(NULL);
  }
  Serial.println("[OBD] ✅ TWAI CAN ready at 500kbps");

  // PIDs to poll — same as EOBD PIDS list
  const uint8_t pids[] = {
    PID_RPM, PID_SPEED, PID_COOLANT_TEMP,
    PID_INTAKE_TEMP, PID_THROTTLE, PID_ENGINE_LOAD,
    PID_INTAKE_PRESS, PID_VOLTAGE
  };
  const int pid_count = sizeof(pids) / sizeof(pids[0]);

  OBD_Data_t data;
  DTC_Data_t dtcs;
  int dtc_check_counter = 0;

  while(true) {
    // ── Poll all PIDs (like EOBD _logging_loop)
    float val;

    if(obd_send_pid(OBD_MODE_01, PID_RPM) && obd_read_response(PID_RPM, &val)) {
      data.rpm = val;
      data.engine_on = (val > 100);
    }
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_SPEED) && obd_read_response(PID_SPEED, &val))
      data.speed = val;
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_COOLANT_TEMP) && obd_read_response(PID_COOLANT_TEMP, &val))
      data.coolant_temp = val;
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_INTAKE_TEMP) && obd_read_response(PID_INTAKE_TEMP, &val))
      data.intake_temp = val;
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_THROTTLE) && obd_read_response(PID_THROTTLE, &val))
      data.throttle_pos = val;
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_ENGINE_LOAD) && obd_read_response(PID_ENGINE_LOAD, &val))
      data.engine_load = val;
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_INTAKE_PRESS) && obd_read_response(PID_INTAKE_PRESS, &val))
      data.intake_press = val;
    vTaskDelay(pdMS_TO_TICKS(50));

    if(obd_send_pid(OBD_MODE_01, PID_VOLTAGE) && obd_read_response(PID_VOLTAGE, &val))
      data.voltage = val;

    data.timestamp = millis();

    // ── Print debug (like EOBD console output)
    Serial.printf("[OBD] RPM:%.0f SPD:%.0f TEMP:%.0f THR:%.1f%% V:%.2fV\n",
                  data.rpm, data.speed, data.coolant_temp,
                  data.throttle_pos, data.voltage);

    // ── Send to telemetry queue
    xQueueSend(telemetry_q, &data, pdMS_TO_TICKS(10));

    // ── Check DTCs every 30 cycles (~30s)
    dtc_check_counter++;
    if(dtc_check_counter >= 30) {
      dtc_check_counter = 0;
      if(obd_read_dtcs(&dtcs) && dtcs.count > 0) {
        Serial.printf("[OBD] ⚠ %d DTC(s) found!\n", dtcs.count);
        for(int i = 0; i < dtcs.count; i++) {
          Serial.printf("  → %s\n", dtcs.codes[i]);
        }
        xQueueSend(dtc_q, &dtcs, pdMS_TO_TICKS(10));
        xEventGroupSetBits(sys_events, DTC_DETECTED_BIT);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(100)); // 100ms cycle
  }
}