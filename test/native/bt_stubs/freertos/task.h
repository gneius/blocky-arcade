#pragma once
#include "FreeRTOS.h"
inline int xTaskCreate(void (*)(void*), const char*, unsigned, void*, unsigned, TaskHandle_t* handle) {
  *handle = nullptr; // The persistence worker is deliberately not started on the host.
  return 1;
}
inline unsigned ulTaskNotifyTake(int, unsigned) { return 0; }
inline void xTaskNotifyGive(TaskHandle_t) {}
