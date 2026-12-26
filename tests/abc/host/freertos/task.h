#pragma once
inline void vTaskDelay(unsigned){}
template<class... Args> int xTaskCreatePinnedToCore(Args...){return pdPASS;}
