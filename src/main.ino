#include <Arduino.h>
#include "EspNowReceiver.h"
#include "EspNowTransmitter.h"

#define RECEIVER 0  // 0 to configure for transmitter code

void setup() {
    Serial.begin(115200);
    
    #if RECEIVER
    esp_now_receiver_setup();
    #else
    esp_now_transmitter_setup();
    create_esp_now_task(1, "Testing ESP-NOW", configMINIMAL_STACK_SIZE*4, 1);   // Use this if you want to use task to send through ESP-NOW
    #endif
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(10000));
}