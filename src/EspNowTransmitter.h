#pragma  once
#include <esp_now.h>
#include <WiFi.h>

// Structure example to send data
// Must match the receiver structure
typedef struct structMessage {
    char a[32];
    int b;
    float c;
    bool d;
} structMessage;

/**
 *  @brief Callback function for Arduino V2.X (usable with PlatformIO)
 *  @param mac_addr
 *  @param status
 */
void on_data_sent(const uint8_t *mac_addr, esp_now_send_status_t status);

// Callback function for Arduino V3.X
// void on_data_sent(const wifi_tx_info_t *info, esp_now_send_status_t status);

/**
 *  @brief  Function to setup ESP-NOW.
 */
void esp_now_transmitter_setup();

/**
 *  @brief  Creating the task esp_now_task
 *  @param taskEnable
 *  @param taskName
 *  @param stackSize
 *  @param priority
 */
void create_esp_now_task(bool taskEnable, const char* taskName, uint32_t stackSize, UBaseType_t priority);

/**
 *  @brief  This task is intended to be used for reading global vars and sending them in a periodic/signalling manner.
 */
void esp_now_task(void *pvParameters);

/**
 *  @brief  Directly send the struct without acknowledgement. Don't use create_esp_now_task function in setup if this is used.
 */
void esp_now_send_without_ack();