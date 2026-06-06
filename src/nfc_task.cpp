#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_PN532.h>
#include "config.h"
#include "shared_data.h"

Adafruit_PN532 nfc(NFC_SS);

void nfc_task(void* pvParameters) {
  Serial.println("[NFC] Task started on Core 1");

  // Take SPI mutex before init
  xSemaphoreTake(spi_mutex, portMAX_DELAY);
  nfc.begin();

  uint32_t versiondata = nfc.getFirmwareVersion();
  if(!versiondata) {
    Serial.println("[NFC] ❌ PN532 not found!");
    xSemaphoreGive(spi_mutex);
    vTaskDelete(NULL);
  }
  nfc.SAMConfig();
  xSemaphoreGive(spi_mutex);
  Serial.println("[NFC] ✅ PN532 ready");

  // Init relay pin
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // locked by default

  NFC_Data_t data;
  uint8_t uid[7];
  uint8_t uid_len;

  while(true) {
    // Try to read a card (100ms timeout)
    xSemaphoreTake(spi_mutex, portMAX_DELAY);
    bool found = nfc.readPassiveTargetID(
                   PN532_MIFARE_ISO14443A,
                   uid, &uid_len, 100);
    xSemaphoreGive(spi_mutex);

    if(found) {
      // Format UID as hex string
      data.valid = true;
      data.timestamp = millis();
      snprintf(data.uid, sizeof(data.uid),
               "%02X%02X%02X%02X",
               uid[0], uid[1], uid[2], uid[3]);

      Serial.printf("[NFC] ✅ Card: %s\n", data.uid);

      // TODO: verify UID against whitelist from Pi 5
      // For now — any card unlocks
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("[NFC] 🔓 Unlocked!");
      vTaskDelay(pdMS_TO_TICKS(3000)); // keep unlocked 3s
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("[NFC] 🔒 Locked");

      xQueueSend(nfc_q, &data, pdMS_TO_TICKS(10));
    }

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}