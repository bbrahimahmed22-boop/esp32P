#pragma once
#include <Arduino.h>

// ── CAN Bus (SN65HVD230)
#define CAN_TX_PIN      GPIO_NUM_22
#define CAN_RX_PIN      GPIO_NUM_21
#define CAN_SPEED       500000        // 500 kbps — standard OBD-II

// ── GPS (NEO-6M) — UART2
#define GPS_RX_PIN      16
#define GPS_TX_PIN      17
#define GPS_BAUD        9600

// ── NFC (PN532) — SPI
#define NFC_SCK         18
#define NFC_MISO        19
#define NFC_MOSI        23
#define NFC_SS          5

// ── GSM (SIM800L) — UART1
#define GSM_TX_PIN      26
#define GSM_RX_PIN      27
#define GSM_BAUD        9600

// ── Relay
#define RELAY_PIN       4

// ── MQTT (Raspberry Pi 5)
#define MQTT_BROKER     "192.168.1.100"
#define MQTT_PORT       1883
#define DEVICE_ID       "car_001"

// ── OBD-II CAN IDs
#define OBD_REQUEST_ID  0x7DF   // functional broadcast (all ECUs)
#define OBD_REPLY_ID    0x7E8   // ECU reply
#define OBD_MODE_01     0x01    // live data
#define OBD_MODE_03     0x03    // read DTCs
#define OBD_MODE_04     0x04    // clear DTCs

// ── PID definitions (from EOBD code)
#define PID_RPM             0x0C
#define PID_SPEED           0x0D
#define PID_COOLANT_TEMP    0x05
#define PID_INTAKE_TEMP     0x0F
#define PID_THROTTLE        0x11
#define PID_ENGINE_LOAD     0x04
#define PID_INTAKE_PRESS    0x0B
#define PID_VOLTAGE         0x42
#define PID_FUEL_LEVEL      0x2F
#define PID_OIL_TEMP        0x5C