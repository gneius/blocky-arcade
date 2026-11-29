#pragma once
#include <cstdint>
#define RTC_DATA_ATTR
using gpio_num_t = int;
using esp_err_t = int;
constexpr esp_err_t ESP_OK=0;
constexpr int ESP_SLEEP_WAKEUP_EXT0=2;
constexpr int GPIO_NUM_0=0;
inline unsigned simulatedSleepCalls = 0;
inline gpio_num_t simulatedWakePin = -1;
inline int simulatedWakeLevel = -1;
inline int esp_sleep_get_wakeup_cause(){return 0;}
inline esp_err_t esp_sleep_enable_ext0_wakeup(gpio_num_t pin,int level){
 simulatedWakePin=pin;simulatedWakeLevel=level;return ESP_OK;
}
inline void esp_deep_sleep_start(){++simulatedSleepCalls;}
