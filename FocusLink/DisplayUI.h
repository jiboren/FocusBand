#ifndef FOCUSLINK_DISPLAYUI_H
#define FOCUSLINK_DISPLAYUI_H

// setup: after Wi-Fi, before sensors. Initializes Wire for CST816S and QMI8658.
void initDisplay();
// Main loop publishes timer, page and battery together. The rendering task
// reads A directly with its own ECG cursor, independent of HTTP clients.
void updateDisplay();
void handleTouch();

#endif
