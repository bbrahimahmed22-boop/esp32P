#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/event_groups.h>
#include "config.h"
#include "shared_data.h"

// ── Define all queues here
QueueHandle_t     telemetry_q;
QueueHandle_t     gps_q;
QueueHandle_t     nfc_q;
QueueHandle_t     dtc_q;
SemaphoreHandle_t spi_mutex;
SemaphoreHandle_t nfc_isr_sem;
EventGroupHandle_t sys_events;

// ── Task declarations
void obd_task       (void* pvParameters);
void gps_task       (void* pvParameters);
void nfc_task       (void* pvParameters);
void telemetry_task (void* pvParameters);
void ota_task       (void* pvParameters);
void watchdog_task  (void* pvParameters);

void setup() {
  Serial.begin(115200);
  Serial.println("\n================================");
  Serial.println("   NexDrive ESP32 — Booting");
  Serial.println("================================");

  // Create queues
  telemetry_q = xQueueCreate(32, sizeof(OBD_Data_t));
  gps_q       = xQueueCreate(8,  sizeof(GPS_Data_t));
  nfc_q       = xQueueCreate(4,  sizeof(NFC_Data_t));
  dtc_q       = xQueueCreate(4,  sizeof(DTC_Data_t));

  // Create semaphores
  spi_mutex   = xSemaphoreCreateMutex();
  nfc_isr_sem = xSemaphoreCreateBinary();

  // Create event group
  sys_events  = xEventGroupCreate();

  // ── CORE 0 — sensors
  xTaskCreatePinnedToCore(obd_task,      "obd_task",      4096, NULL, 5, NULL, 0);
  xTaskCreatePinnedToCore(gps_task,      "gps_task",      3072, NULL, 5, NULL, 0);
  xTaskCreatePinnedToCore(watchdog_task, "watchdog_task", 2048, NULL, 2, NULL, 0);

  // ── CORE 1 — connectivity
  xTaskCreatePinnedToCore(nfc_task,       "nfc_task",       4096, NULL, 6, NULL, 1);
  xTaskCreatePinnedToCore(telemetry_task, "telemetry_task", 8192, NULL, 4, NULL, 1);
  xTaskCreatePinnedToCore(ota_task,       "ota_task",       8192, NULL, 3, NULL, 1);

  Serial.println("✅ All tasks created");
}

void loop() {
  vTaskDelete(NULL);
}