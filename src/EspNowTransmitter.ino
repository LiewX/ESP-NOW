/*
  Rui Santos
  Complete project details at https://RandomNerdTutorials.com/esp-now-esp32-arduino-ide/

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files.

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.
*/
#include <esp_now.h>
#include <WiFi.h>
#include "EspNowTransmitter.h"

#define TRANSMIT_DEBUG 0
#define USE_ACKNOWLEDGEMENT 0

#if TRANSMIT_DEBUG
    void esp_now_test_task(void *pvParameters);
    TaskHandle_t xTask_EspNowTestLoop = nullptr;
#endif

// Receiver MAC Address
uint8_t broadcastAddress[] = {0x8C, 0x4F, 0x00, 0x30, 0x1A, 0x60};

// Task Handle
TaskHandle_t xTask_EspNowAck = nullptr;

// Create a struct message called transmitData
#if TRANSMIT_DEBUG
typedef struct DebugStructMsg {
    char a[32];
    int b;
    float c;
    bool d;
} DebugStructMsg;
DebugStructMsg transmitData;
#else
structMessage transmitData;
#endif

esp_now_peer_info_t peerInfo;

// callback when data is sent
void on_data_sent(const uint8_t *mac_addr, esp_now_send_status_t status) {
    #if TRANSMIT_DEBUG
    char macStr[18];
    snprintf(macStr, sizeof(macStr),
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_addr[0], mac_addr[1], mac_addr[2],
             mac_addr[3], mac_addr[4], mac_addr[5]);

    Serial.print("Last Packet Sent to: ");
    Serial.println(macStr);

    Serial.print("Status: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
    #endif

    // Notify acknowledgement RTOS task
    uint32_t notifyVal = (status == ESP_NOW_SEND_SUCCESS) ? 1 : 0;
    #if !TRANSMIT_DEBUG
    xTaskNotify(xTask_EspNowAck, notifyVal, eSetValueWithOverwrite);
    #else
    xTaskNotify(xTask_EspNowTestLoop, notifyVal, eSetValueWithOverwrite);
    #endif
}
// Use this if you're using Arduino IDE. Rmb to change header file as well. Previous function may work with Arduino IDE
// void on_data_sent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
//     // You don’t get MAC directly here, but info->des_addr holds it
//     char macStr[18];
//     snprintf(macStr, sizeof(macStr),
//             "%02X:%02X:%02X:%02X:%02X:%02X",
//             info->des_addr[0], info->des_addr[1], info->des_addr[2],
//             info->des_addr[3], info->des_addr[4], info->des_addr[5]);

//     #if TRANSMIT_DEBUG
//     Serial.print("Last Packet Sent to: ");
//     Serial.println(macStr);

//     Serial.print("Status: ");
//     Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
//     #endif

//     // Notify acknowledgement RTOS task
//     uint32_t notifyVal = (status == ESP_NOW_SEND_SUCCESS) ? 1 : 0;
//     #if !TRANSMIT_DEBUG
//     xTaskNotify(xTask_EspNowAck, notifyVal, eSetValueWithOverwrite);
//     #else
//     xTaskNotify(xTask_EspNowTestLoop, notifyVal, eSetValueWithOverwrite);
//     #endif

// }


void esp_now_transmitter_setup() {
    // Set device as a Wi-Fi Station
    WiFi.mode(WIFI_STA);

    // Init ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return;
    }

    // Once ESPNow is successfully Init, we will register for Send CB to
    // get the status of Transmitted packet
    #if USE_ACKNOWLEDGEMENT
    esp_now_register_send_cb(on_data_sent);
    #endif

    // Register peer
    // memset(&peerInfo, 0, sizeof(peerInfo)); //Todo: try this line
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    // Add peer
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer");
        return;
    }
}

void create_esp_now_task(bool taskEnable, const char* taskName, uint32_t stackSize, UBaseType_t priority) {
    if (taskEnable) {
        BaseType_t status;
        #if !TRANSMIT_DEBUG
            status = xTaskCreate(esp_now_task, taskName, stackSize, NULL, priority, &xTask_EspNowAck);
        #else 
            status = xTaskCreate(esp_now_test_task, taskName, stackSize, NULL, priority, &xTask_EspNowTestLoop);
        #endif

        if (status != pdPASS) {
            Serial.printf("Failed to create task '%s'.\n", taskName);
            return;
        }

        #if !TRANSMIT_DEBUG
            Serial.printf("'%s' created successfully.\n", taskName);
        #else
            Serial.printf("'%s' created successfully.\nWARNING: '%s' IS IN TRANSMIT_DEBUG MODE", taskName, taskName);
        #endif
    }
}

void esp_now_test_task(void *pvParameters) {
    uint32_t ulNotificationValue = 0;
    bool lastMsgSendStatus = false;
    transmitData.b = 0;
    for (;;) {
        // Set values to send
        strcpy(transmitData.a, "THIS IS A CHAR");
        transmitData.b++;
        transmitData.c = 1.2;
        transmitData.d = false;
        
        #if !USE_ACKNOWLEDGEMENT
            // Send message via ESP-NOW
            esp_err_t result = esp_now_send(broadcastAddress, (uint8_t*) &transmitData, sizeof(transmitData));
            if (result == ESP_OK) Serial.println("Sent with success");

        #else
        while (true) {
            // Send message via ESP-NOW
            esp_err_t result = esp_now_send(broadcastAddress, (uint8_t*) &transmitData, sizeof(transmitData));
            
            if (result == ESP_OK) {
                Serial.println("Sent with success");
                if (xTaskNotifyWait(0, 0xFFFFFFFF, &ulNotificationValue, pdMS_TO_TICKS(500)) == pdTRUE) {
                    lastMsgSendStatus = ulNotificationValue ? true : false;
                } else {
                    lastMsgSendStatus = false; // timeout, no response
                    Serial.println("Timeout for acknowledgement");
                }
            }
            else {
                lastMsgSendStatus = false;
                Serial.println("Error sending the data");          
            }
            // Send msg again if callback fails
            if (lastMsgSendStatus == true) break;
            else {
                vTaskDelay(pdMS_TO_TICKS(100));;
                Serial.println("Acknowledgement failed");
            }
        }
        #endif

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void esp_now_task(void *pvParameters) {
    uint32_t ulNotificationValue = 0;
    bool lastMsgSendStatus = false;
    for (;;) {
        // Todo: Get data and format to struct msg either periodically or through a signal by notification/semaphore
        
        // Send message via ESP-NOW
        #if !USE_ACKNOWLEDGEMENT
        esp_now_send(broadcastAddress, (uint8_t*) &transmitData, sizeof(transmitData));
        #else
        while (true) {
            esp_err_t result = esp_now_send(broadcastAddress, (uint8_t*) &transmitData, sizeof(transmitData));

            if (result == ESP_OK){
                // Check with callback function to verify acknowledgement
                if (xTaskNotifyWait(0, 0xFFFFFFFF, &ulNotificationValue, pdMS_TO_TICKS(500)) == pdTRUE) {
                    lastMsgSendStatus = ulNotificationValue ? true : false;
                } else {
                    lastMsgSendStatus = false; // timeout, no response
                }
            }

            // Send msg again if callback fails
            if (lastMsgSendStatus == true) break;
            else vTaskDelay(pdMS_TO_TICKS(100));;
        }
        #endif
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void esp_now_send_without_ack() {
    esp_now_send(broadcastAddress, (uint8_t*) &transmitData, sizeof(transmitData));
}