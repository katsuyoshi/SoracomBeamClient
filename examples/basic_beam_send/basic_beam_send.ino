#include <Arduino.h>

// Define TINY_GSM_MODEM_SIM7080 in platformio.ini build_flags
// #define TINY_GSM_MODEM_SIM7080
// #define TINY_GSM_DEBUG Serial

#include <SoracomBeamClient.h>

// UART pins for CAT-M module
#define CATM_TX_PIN 13
#define CATM_RX_PIN 15

HardwareSerial SerialAT(1);
SoracomBeamClient beam(SerialAT, CATM_RX_PIN, CATM_TX_PIN, 57600);

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("=== SoracomBeamClient Example ===");

    if (!beam.begin()) {
        Serial.println("Modem setup failed. Will retry in loop.");
    }
}

void loop() {
    if (!beam.isConnected()) {
        Serial.println("Reconnecting...");
        if (!beam.begin()) {
            delay(10000);
            return;
        }
    }

    // Enqueue sensor data to channels
    beam.enqueueTx(0, (int32_t)25);    // ch0: temperature
    beam.enqueueTx(1, (float)60.5);    // ch1: humidity

    if (beam.send()) {
        Serial.println("Data sent successfully.");
    } else {
        Serial.println("Failed to send data.");
    }

    delay(60000);
}
