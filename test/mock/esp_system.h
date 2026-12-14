#pragma once
enum { ESP_RST_POWERON = 1, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT };
extern int simResetReason;
inline int esp_reset_reason() { return simResetReason; }
