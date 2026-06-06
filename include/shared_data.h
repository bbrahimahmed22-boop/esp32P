#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/event_groups.h>

// ── OBD data struct (matches EOBD PIDS list exactly)
typedef struct {
  float   rpm;            // PID 0x0C
  float   speed;          // PID 0x0D
  float   coolant_temp;   // PID 0x05
  float   intake_temp;    // PID 0x0F
  float   throttle_pos;   // PID 0x11
  float   engine_load;    // PID 0x04
  float   intake_press;   // PID 0x0B
  float   voltage;        // PID 0x42
  float   fuel_level;     // PID 0x2F
  bool    engine_on;
  long    timestamp;
} OBD_Data_t;

// ── GPS data struct
typedef struct {
  double  lat;
  double  lng;
  float   speed_gps;
  float   altitude;
  bool    valid;
  long    timestamp;
} GPS_Data_t;

// ── NFC struct
typedef struct {
  char    uid[32];
  bool    valid;
  long    timestamp;
} NFC_Data_t;

// ── DTC struct
typedef struct {
  char    codes[10][8];   // up to 10 DTCs
  int     count;
  long    timestamp;
} DTC_Data_t;

// ── Global queues (defined in main.cpp)
extern QueueHandle_t    telemetry_q;
extern QueueHandle_t    gps_q;
extern QueueHandle_t    nfc_q;
extern QueueHandle_t    dtc_q;
extern SemaphoreHandle_t spi_mutex;
extern SemaphoreHandle_t nfc_isr_sem;
extern EventGroupHandle_t sys_events;

// ── Event bits
#define WIFI_CONNECTED_BIT    BIT0
#define MQTT_CONNECTED_BIT    BIT1
#define GPS_FIX_BIT           BIT2
#define OTA_READY_BIT         BIT3
#define DTC_DETECTED_BIT      BIT4