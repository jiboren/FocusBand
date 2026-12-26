#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>

#include "DataTypes.h"
#include "Sensors.h"
#include "BoardConfig.h"
#include "DisplayUI.h"
#include "StudyManager.h"
#include "LCD_1in28.h"
#include "GUI_Paint.h"
#include "CST816S.h"

/*
 * DisplayUI.cpp —— 成员 B：1.28 寸圆屏 + CST816S 触摸 + FocusLink 界面
 * ----------------------------------------------------------------------------
 * 页面：HOME / ECG / BREATH / AIR / HELP
 * 手势：
 *   单击：HOME 页开始/暂停；BREATH 页结束休息；其它页返回 HOME
 *   双击：开始/结束休息
 *   左右滑：切换页面
 *   长按：稍后提醒/忽略一次（仅黄/红提醒时有效）
 *
 * 并发模型：
 *   - 主循环（核心 1）调用 updateSensors/handleTouch/updateStudyState/
 *     updateCommunication/updateDisplay；
 *   - UI 任务（核心 0）只负责绘制和 SPI 刷屏（约 20 fps）；
 *   - updateDisplay() 把 A 的 SensorSnapshot、C 的 studyState、B 的
 *     deviceState 快照和新的心电采样发布给 UI 任务，不阻塞传感器采样；
 *   - 触摸在 handleTouch()（主循环）中读取，页面状态和 StudyManager
 *     的调用都在主循环里，UI 任务只读快照。
 */

// 公共全局量：deviceState 由 B 维护；sensorData/studyState 分别由 A/C 定义。
DeviceState deviceState;

// LCD_1IN28_Clear() 内部使用该符号；必须且只能定义一次。
UWORD *BlackImage = nullptr;

// 颜色（RGB565）—— 深色表盘 + 薄荷绿/柔和蓝/暖琥珀
static const uint16_t UI_BG          = 0x0000;   // 纯黑，圆屏对比度最好
static const uint16_t UI_CARD        = 0x10A2;   // 深石板色卡片
static const uint16_t UI_CARD2       = 0x18E3;   // 稍亮的胶囊/强调卡片
static const uint16_t UI_RING_BG     = 0x18E3;
static const uint16_t UI_GRID        = 0x1A66;
static const uint16_t UI_TEXT        = 0xFFFF;
static const uint16_t UI_MUTED       = 0x8C71;
static const uint16_t UI_DIM         = 0x4A69;
static const uint16_t UI_GREEN       = 0x2FE6;   // 薄荷绿
static const uint16_t UI_GREEN_GLOW  = 0x0A01;
static const uint16_t UI_YELLOW      = 0xFFE0;
static const uint16_t UI_RED         = 0xF800;
static const uint16_t UI_DARK_RED    = 0x8000;
static const uint16_t UI_BLUE        = 0x4D7F;
static const uint16_t UI_BLUE_GLOW   = 0x0A2A;
static const uint16_t UI_BREATH      = 0x2D7F;
static const uint16_t UI_BREATH_MID  = 0x1D5F;
static const uint16_t UI_BREATH_GLOW = 0x0A2A;
static const uint16_t UI_BREATH_RING = 0x1A66;

enum UiPage {
    PAGE_HOME = 0,
    PAGE_VITALS,
    PAGE_ECG,
    PAGE_AIR,
    PAGE_BREATH,
    PAGE_HELP,
    PAGE_COUNT
};

static UWORD *gFrameBuffer = nullptr;
static CST816S gTouch(BOARD_TOUCH_SDA, BOARD_TOUCH_SCL, BOARD_TOUCH_RST, BOARD_TOUCH_IRQ);
static volatile UiPage gPage = PAGE_HOME;

static portMUX_TYPE gUiMux = portMUX_INITIALIZER_UNLOCKED;
static SensorSnapshot gSnapSensor;
static StudyState gSnapStudy;
static DeviceState gSnapDevice;
static bool gSnapReady = false;

static int16_t gEcgRing[FOCUSLINK_ECG_RING_SIZE];
static uint16_t gEcgHead = 0;
static uint16_t gEcgTail = 0;

static int16_t gEcgPlot[FOCUSLINK_ECG_PLOT_POINTS];
static uint16_t gEcgPlotCount = 0;
static float gEnvPlot[FOCUSLINK_ENV_PLOT_POINTS];
static uint8_t gEnvPlotCount = 0;
static uint8_t gEnvPlotHead = 0;

static uint32_t sLastTouchPollMs = 0;
static bool sTouchActive = false;
static bool sTouchLongSent = false;
static int sTouchStartX = 0;
static int sTouchStartY = 0;
static int sTouchLastX = 0;
static int sTouchLastY = 0;
static uint32_t sTouchStartMs = 0;
static bool sTapPending = false;
static uint32_t sTapPendingMs = 0;
static StudyPhase sLastPhase = STUDY_IDLE;
static uint32_t sLastBatteryMs = 0;
static float sBatteryVolts = 0.0f;
static bool sBatteryInit = false;
static uint32_t sLastEcgSeq = 0;
static bool sUiStarted = false;

static void uiTaskEntry(void *pv);

// ---------------------------------------------------------------------------
// 小工具
// ---------------------------------------------------------------------------

static bool uiRedFlash(uint32_t nowMs)
{
    return ((nowMs / 450UL) & 1UL) != 0;
}

static void uiDrawCentered(int y, const char *text, sFONT *font, uint16_t fg, uint16_t bg)
{
    if (!text || !font) return;
    int w = (int)strlen(text) * (int)font->Width;
    int x = 120 - w / 2;
    if (x < 0) x = 0;
    Paint_DrawString_EN((UWORD)x, (UWORD)y, text, font, fg, bg);
}

static void uiDrawRoundRect(int x0, int y0, int x1, int y1, int r, uint16_t color)
{
    if (r < 1) r = 1;
    if (r > (x1 - x0) / 2) r = (x1 - x0) / 2;
    if (r > (y1 - y0) / 2) r = (y1 - y0) / 2;

    Paint_DrawRectangle(x0 + r, y0, x1 - r, y1, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawRectangle(x0, y0 + r, x1, y1 - r, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(x0 + r, y0 + r, r, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(x1 - r, y0 + r, r, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(x0 + r, y1 - r, r, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(x1 - r, y1 - r, r, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
}

static void uiDrawInfoPill(int cx, int cy, int w, int h, const char *text,
                           sFONT *font, uint16_t fg, uint16_t bg)
{
    uiDrawRoundRect(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, h / 2, bg);
    if (!text || !font) return;
    int tw = (int)strlen(text) * (int)font->Width;
    Paint_DrawString_EN((UWORD)(cx - tw / 2),
                        (UWORD)(cy - (int)font->Height / 2),
                        text, font, fg, bg);
}

static void uiDrawStatusChip(int cy, const char *text, uint16_t color)
{
    if (!text) return;
    int tw = (int)strlen(text) * (int)Font12.Width;
    int w = tw + 12;
    uiDrawRoundRect(120 - w / 2, cy - 11, 120 + w / 2, cy + 11, 11, UI_CARD2);
    Paint_DrawString_EN((UWORD)(120 - tw / 2), (UWORD)(cy - 6),
                        text, &Font12, color, UI_CARD2);
}

static void uiDrawPageDots(UiPage page)
{
    const int y = 28;
    const int spacing = 10;
    const int firstX = 120 - ((PAGE_COUNT - 1) * spacing) / 2;
    for (int i = 0; i < PAGE_COUNT; i++) {
        if ((int)page == i) {
            Paint_DrawCircle(firstX + i * spacing, y, 3, UI_TEXT, DOT_PIXEL_1X1, DRAW_FILL_FULL);
        } else {
            Paint_DrawCircle(firstX + i * spacing, y, 2, UI_DIM, DOT_PIXEL_1X1, DRAW_FILL_FULL);
        }
    }
}

static void uiDrawTitle(const char *title)
{
    uiDrawCentered(40, title, &Font16, UI_TEXT, UI_BG);
}

static void uiDrawSegment(int x, int y, int w, int h, int seg, uint16_t color)
{
    const int t = 4;
    switch (seg) {
        case 0:
            Paint_DrawLine(x + t, y, x + w - t, y, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
        case 1:
            Paint_DrawLine(x + w, y + t, x + w, y + h / 2, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
        case 2:
            Paint_DrawLine(x + w, y + h / 2, x + w, y + h - t, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
        case 3:
            Paint_DrawLine(x + t, y + h, x + w - t, y + h, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
        case 4:
            Paint_DrawLine(x, y + h / 2, x, y + h - t, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
        case 5:
            Paint_DrawLine(x, y + t, x, y + h / 2, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
        default:
            Paint_DrawLine(x + t, y + h / 2, x + w - t, y + h / 2, color, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
            break;
    }
}

static void uiDrawDigit7Seg(int x, int y, int digit, uint16_t color, uint16_t dim)
{
    static const uint8_t kMap[10] = {
        0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
    };
    if (digit < 0 || digit > 9) digit = 0;
    uint8_t m = kMap[digit];
    const int w = 26;
    const int h = 46;
    for (int s = 0; s < 7; s++) {
        uiDrawSegment(x, y, w, h, s, (m & (1U << s)) ? color : dim);
    }
}

static void uiDrawTime7Seg(uint32_t sec, uint16_t color, uint16_t dim)
{
    uint32_t mm = sec / 60UL;
    uint32_t ss = sec % 60UL;
    if (mm > 99UL) mm = 99UL;
    int d[4] = {(int)(mm / 10UL), (int)(mm % 10UL), (int)(ss / 10UL), (int)(ss % 10UL)};
    const int xs[4] = {52, 82, 132, 162};
    const int y = 80;
    for (int i = 0; i < 4; i++) {
        uiDrawDigit7Seg(xs[i], y, d[i], color, dim);
    }
    Paint_DrawCircle(120, y + 15, 2, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(120, y + 31, 2, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
}

static void uiDrawIconHeart(int cx, int cy, uint16_t color)
{
    Paint_DrawCircle(cx - 4, cy - 3, 5, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(cx + 4, cy - 3, 5, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(cx, cy + 2, 6, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawLine(cx - 8, cy - 1, cx, cy + 9, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
    Paint_DrawLine(cx + 8, cy - 1, cx, cy + 9, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
}

static void uiDrawIconDrop(int cx, int cy, uint16_t color)
{
    Paint_DrawCircle(cx, cy + 3, 6, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(cx, cy - 1, 4, color, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawLine(cx, cy - 8, cx, cy - 1, color, DOT_PIXEL_3X3, LINE_STYLE_SOLID);
}

static void uiDrawIconPulse(int cx, int cy, uint16_t color)
{
    Paint_DrawLine(cx - 10, cy, cx - 4, cy, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
    Paint_DrawLine(cx - 4, cy, cx - 1, cy - 7, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
    Paint_DrawLine(cx - 1, cy - 7, cx + 2, cy + 7, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
    Paint_DrawLine(cx + 2, cy + 7, cx + 5, cy, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
    Paint_DrawLine(cx + 5, cy, cx + 10, cy, color, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
}

static void uiDrawMetricCard(int cy, int icon, const char *label, const char *value)
{
    uiDrawRoundRect(32, cy - 19, 208, cy + 19, 12, UI_CARD);
    if (icon == 0) uiDrawIconHeart(52, cy, UI_RED);
    else if (icon == 1) uiDrawIconDrop(52, cy, UI_BLUE);
    else uiDrawIconPulse(52, cy, UI_GREEN);

    Paint_DrawString_EN(70, (UWORD)(cy - 18), label, &Font12, UI_MUTED, UI_CARD);
    Paint_DrawString_EN(70, (UWORD)(cy - 6), value, &Font20, UI_TEXT, UI_CARD);
}

static void uiDrawShell(UiPage page)
{
    Paint_DrawCircle(120, 120, 117, UI_CARD, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
    Paint_DrawCircle(120, 120, 114, UI_RING_BG, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
    for (int i = 0; i < 12; i++) {
        float a = (i * 30.0f - 90.0f) * 0.01745329252f;
        int r1 = 110;
        int r2 = 114;
        int x1 = (int)(120.0f + r1 * cosf(a) + 0.5f);
        int y1 = (int)(120.0f + r1 * sinf(a) + 0.5f);
        int x2 = (int)(120.0f + r2 * cosf(a) + 0.5f);
        int y2 = (int)(120.0f + r2 * sinf(a) + 0.5f);
        Paint_DrawLine(x1, y1, x2, y2, UI_CARD2, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
    }
    uiDrawPageDots(page);
}

static void uiDrawArc(float x0, float y0, float r, float startDeg, float endDeg,
                      uint16_t color, DOT_PIXEL width)
{
    float sweep = endDeg - startDeg;
    if (sweep <= 0.0f) return;
    int steps = (int)(sweep / 3.0f) + 1;
    int px = 0, py = 0;
    for (int i = 0; i <= steps; i++) {
        float a = (startDeg + sweep * ((float)i / (float)steps)) * 0.01745329252f;
        int x = (int)(x0 + r * cosf(a) + 0.5f);
        int y = (int)(y0 + r * sinf(a) + 0.5f);
        if (i > 0) Paint_DrawLine(px, py, x, y, color, width, LINE_STYLE_SOLID);
        px = x;
        py = y;
    }
}

static float uiRingProgress(const StudyState &st)
{
    if (st.phase == STUDY_FOCUS && st.focusTargetSec > 0) {
        return (float)st.currentFocusSec / (float)st.focusTargetSec;
    }
    if (st.phase == STUDY_REST && st.restTargetSec > 0) {
        return (float)st.restRemainingSec / (float)st.restTargetSec;
    }
    return 0.0f;
}

static uint16_t uiRingColor(const StudyState &st, uint32_t nowMs)
{
    if (st.phase == STUDY_REST) return UI_BLUE;
    if (st.phase != STUDY_FOCUS) return UI_MUTED;
    if (!st.running) return UI_MUTED;
    if (st.level == LEVEL_RED) return uiRedFlash(nowMs) ? UI_RED : UI_DARK_RED;
    if (st.level == LEVEL_YELLOW) return UI_YELLOW;
    return UI_GREEN;
}

static float uiHeartRate(const SensorSnapshot &s)
{
    // ECG 心率优先；没有 ECG 时退回光学脉率。
    if (s.heartRateValid) return s.heartRate;
    if (s.pulseValid) return s.pulseRate;
    return 0.0f;
}

static const char *uiStatusText(const StudyState &st, uint32_t nowMs, uint16_t &color)
{
    if (st.phase == STUDY_REST) {
        color = UI_BLUE;
        return "REST";
    }
    if (st.phase == STUDY_FOCUS && !st.running) {
        color = UI_MUTED;
        return "PAUSED";
    }
    if (st.phase == STUDY_FOCUS && st.snoozeRemainingSec > 0) {
        color = UI_MUTED;
        return "SNOOZED";
    }
    if (st.level == LEVEL_RED) {
        color = uiRedFlash(nowMs) ? UI_RED : UI_DARK_RED;
        return "REST NOW!";
    }
    if (st.level == LEVEL_YELLOW) {
        color = UI_YELLOW;
        return "BREAK?";
    }
    if (st.phase == STUDY_FOCUS) {
        color = UI_GREEN;
        return "FOCUS";
    }
    color = UI_TEXT;
    return "READY";
}

static void uiDrawGrid(int x0, int y0, int x1, int y1)
{
    Paint_DrawRectangle(x0, y0, x1, y1, UI_GRID, DOT_PIXEL_1X1, DRAW_FILL_EMPTY);
    for (int i = 1; i <= 3; i++) {
        int x = x0 + (x1 - x0) * i / 4;
        int y = y0 + (y1 - y0) * i / 4;
        Paint_DrawLine(x, y0, x, y1, UI_GRID, DOT_PIXEL_1X1, LINE_STYLE_DOTTED);
        Paint_DrawLine(x0, y, x1, y, UI_GRID, DOT_PIXEL_1X1, LINE_STYLE_DOTTED);
    }
}

// ---------------------------------------------------------------------------
// 页面绘制
// ---------------------------------------------------------------------------

static void uiDrawHome(const SensorSnapshot &s, const StudyState &st, const DeviceState &dv,
                       uint32_t nowMs)
{
    uint16_t statusColor;
    const char *status = uiStatusText(st, nowMs, statusColor);
    uiDrawStatusChip(46, status, statusColor);

    uint32_t sec;
    const char *label;
    if (st.phase == STUDY_REST) {
        sec = st.restRemainingSec;
        label = "REMAINING";
    } else if (st.phase == STUDY_FOCUS) {
        sec = st.currentFocusSec;
        label = "ELAPSED";
    } else {
        sec = st.focusTargetSec;
        label = "TARGET";
    }
    uiDrawCentered(64, label, &Font12, UI_MUTED, UI_BG);
    uiDrawTime7Seg(sec, UI_TEXT, UI_DIM);

    char hr[12], ox[16], buf[40];
    if (s.heartRateValid || s.pulseValid) {
        snprintf(hr, sizeof(hr), "HR %d", (int)lroundf(uiHeartRate(s)));
    } else {
        strcpy(hr, "HR --");
    }
    if (s.spo2Valid) {
        snprintf(ox, sizeof(ox), "SpO2 %d", (int)lroundf(s.spo2));
    } else {
        strcpy(ox, "SpO2 --");
    }
    uiDrawInfoPill(70, 142, 92, 24, hr, &Font12, UI_TEXT, UI_CARD2);
    uiDrawInfoPill(168, 142, 100, 24, ox, &Font12, UI_TEXT, UI_CARD2);

    if (s.hrvValid && s.environmentValid) {
        snprintf(buf, sizeof(buf), "HRV %d  AIR %.1f", (int)lroundf(s.hrv), s.environment);
    } else if (s.hrvValid) {
        snprintf(buf, sizeof(buf), "HRV %d  AIR --", (int)lroundf(s.hrv));
    } else if (s.environmentValid) {
        snprintf(buf, sizeof(buf), "HRV --  AIR %.1f", s.environment);
    } else {
        strcpy(buf, "HRV --  AIR --");
    }
    uiDrawCentered(160, buf, &Font12, UI_MUTED, UI_BG);

    if (dv.batteryVolts > 1.0f) {
        snprintf(buf, sizeof(buf), "BAT %u%%", (unsigned)dv.batteryPercent);
        uint16_t c = (dv.batteryPercent < 15) ? UI_RED
                   : (dv.batteryPercent < 30 ? UI_YELLOW : UI_MUTED);
        uiDrawCentered(178, buf, &Font12, c, UI_BG);
    } else {
        uiDrawCentered(178, "BAT --", &Font12, UI_MUTED, UI_BG);
    }

    uiDrawCentered(200, "SWIPE", &Font8, UI_DIM, UI_BG);
}

static void uiDrawVitals(const SensorSnapshot &s, const StudyState &st, uint32_t nowMs)
{
    uiDrawTitle("VITALS");

    char buf[24];
    if (s.heartRateValid || s.pulseValid) {
        snprintf(buf, sizeof(buf), "%d BPM", (int)lroundf(uiHeartRate(s)));
    } else {
        strcpy(buf, "-- BPM");
    }
    uiDrawMetricCard(86, 0, "HEART RATE", buf);

    if (s.spo2Valid) {
        snprintf(buf, sizeof(buf), "%d %%", (int)lroundf(s.spo2));
    } else {
        strcpy(buf, "-- %");
    }
    uiDrawMetricCard(132, 1, "SpO2", buf);

    if (s.hrvValid) {
        snprintf(buf, sizeof(buf), "%d ms", (int)lroundf(s.hrv));
    } else {
        strcpy(buf, "-- ms");
    }
    uiDrawMetricCard(178, 2, "HRV RMSSD", buf);

    uint16_t color;
    const char *status = uiStatusText(st, nowMs, color);
    uiDrawStatusChip(212, status, color);
}

static void uiDrawEcg(const SensorSnapshot &s, const StudyState &st, uint32_t nowMs)
{
    (void)st;
    (void)nowMs;
    uiDrawTitle("ECG");

    const int x0 = 32, x1 = 208, y0 = 72, y1 = 150;
    const int cy = 111, half = 36;
    uiDrawRoundRect(18, 62, 222, 160, 16, UI_CARD);
    uiDrawGrid(x0, y0, x1, y1);

    if (!s.ecgValid) {
        uiDrawCentered(100, "LEADS OFF", &Font16, UI_RED, UI_CARD);
        Paint_DrawLine(x0, cy, x1, cy, UI_MUTED, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
    } else if (gEcgPlotCount < 2) {
        uiDrawCentered(100, "WAITING", &Font12, UI_MUTED, UI_CARD);
    } else {
        int16_t mn = 32767, mx = -32768;
        for (uint16_t i = 0; i < gEcgPlotCount; i++) {
            if (gEcgPlot[i] < mn) mn = gEcgPlot[i];
            if (gEcgPlot[i] > mx) mx = gEcgPlot[i];
        }
        if ((int32_t)mx - (int32_t)mn < 200) {
            int center = ((int32_t)mn + (int32_t)mx) / 2;
            mn = (int16_t)(center - 100);
            mx = (int16_t)(center + 100);
        }
        float mid = ((float)mn + (float)mx) * 0.5f;
        float range = (float)mx - (float)mn;
        float scale = (range > 1.0f) ? ((float)half / (range * 0.5f)) : 1.0f;

        int px = x0, py = cy;
        for (uint16_t i = 0; i < gEcgPlotCount; i++) {
            int x = x0 + (int)((long)(x1 - x0) * (long)i / (long)(gEcgPlotCount - 1));
            float v = ((float)gEcgPlot[i] - mid) * scale;
            int y = cy - (int)lroundf(v);
            if (y < y0 + 2) y = y0 + 2;
            if (y > y1 - 2) y = y1 - 2;
            if (i > 0) {
                Paint_DrawLine(px, py, x, y, UI_GREEN_GLOW, DOT_PIXEL_4X4, LINE_STYLE_SOLID);
                Paint_DrawLine(px, py, x, y, UI_GREEN, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
            }
            px = x;
            py = y;
        }
    }

    char buf[24];
    if (s.heartRateValid || s.pulseValid) {
        snprintf(buf, sizeof(buf), "HR %d", (int)lroundf(uiHeartRate(s)));
    } else {
        strcpy(buf, "HR --");
    }
    uiDrawInfoPill(120, 180, 160, 28, buf, &Font20, UI_TEXT, UI_CARD2);

    if (s.hrvValid) {
        snprintf(buf, sizeof(buf), "HRV %d ms", (int)lroundf(s.hrv));
    } else {
        strcpy(buf, "HRV --");
    }
    uiDrawCentered(204, buf, &Font12, UI_MUTED, UI_BG);
}

static void uiDrawBreath(const StudyState &st, uint32_t nowMs)
{
    uiDrawTitle("BREATH");

    const int cx = 120, cy = 128;
    float phase = (float)(nowMs % 8000UL) / 8000.0f;
    float expand = 0.5f - 0.5f * cosf(phase * 6.28318530718f);
    int r = 38 + (int)(24.0f * expand + 0.5f);

    Paint_DrawCircle(cx, cy, r + 5, UI_BREATH_GLOW, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(cx, cy, r + 2, UI_BREATH_MID, DOT_PIXEL_1X1, DRAW_FILL_FULL);
    Paint_DrawCircle(cx, cy, r, UI_BREATH, DOT_PIXEL_1X1, DRAW_FILL_FULL);

    uiDrawArc(cx, cy, 68, -90.0f, 270.0f, UI_RING_BG, DOT_PIXEL_2X2);
    uiDrawArc(cx, cy, 68, -90.0f, -90.0f + 360.0f * phase, UI_BREATH, DOT_PIXEL_2X2);

    const char *label = (phase < 0.5f) ? "INHALE" : "EXHALE";
    int tw = (int)strlen(label) * (int)Font12.Width;
    Paint_DrawString_EN((UWORD)(cx - tw / 2), (UWORD)(cy - 6),
                        label, &Font12, UI_TEXT, UI_BREATH);

    char buf[24];
    if (st.phase == STUDY_REST) {
        uint32_t sec = st.restRemainingSec;
        uint32_t mm = sec / 60UL;
        uint32_t ss = sec % 60UL;
        if (mm > 99UL) mm = 99UL;
        snprintf(buf, sizeof(buf), "REST %02u:%02u", (unsigned)mm, (unsigned)ss);
        uiDrawCentered(210, buf, &Font12, UI_BLUE, UI_BG);
    } else {
        uiDrawCentered(210, "2X REST", &Font12, UI_MUTED, UI_BG);
    }
}

static void uiDrawAir(const SensorSnapshot &s, const DeviceState &dv)
{
    (void)dv;
    uiDrawTitle("AIR");

    const int x0 = 32, x1 = 208, y0 = 72, y1 = 150;
    const int cy = (y0 + y1) / 2;
    uiDrawRoundRect(18, 62, 222, 160, 16, UI_CARD);

    if (!s.environmentValid || gEnvPlotCount < 2) {
        uiDrawGrid(x0, y0, x1, y1);
        uiDrawCentered(100, s.environmentValid ? "WAITING" : "NO DATA",
                       &Font12, UI_MUTED, UI_CARD);
    } else {
        float mn = gEnvPlot[0], mx = gEnvPlot[0];
        for (uint8_t i = 0; i < gEnvPlotCount; i++) {
            if (gEnvPlot[i] < mn) mn = gEnvPlot[i];
            if (gEnvPlot[i] > mx) mx = gEnvPlot[i];
        }
        if (mx - mn < 2.0f) {
            float center = (mn + mx) * 0.5f;
            mn = center - 1.0f;
            mx = center + 1.0f;
        }
        float mid = (mn + mx) * 0.5f;
        float range = mx - mn;
        float scale = (range > 1.0f) ? (36.0f / (range * 0.5f)) : 1.0f;
        int start = (int)gEnvPlotHead - (int)gEnvPlotCount;
        if (start < 0) start += FOCUSLINK_ENV_PLOT_POINTS;

        // 曲线下方浅色面积
        for (int i = 0; i < gEnvPlotCount; i++) {
            int idx = (start + i) % FOCUSLINK_ENV_PLOT_POINTS;
            int x = x0 + (x1 - x0) * i / (gEnvPlotCount - 1);
            float v = ((float)gEnvPlot[idx] - mid) * scale;
            int y = cy - (int)lroundf(v);
            if (y < y0 + 2) y = y0 + 2;
            if (y > y1 - 2) y = y1 - 2;
            Paint_DrawLine(x, y, x, y1 - 2, UI_BLUE_GLOW, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
        }

        uiDrawGrid(x0, y0, x1, y1);

        int px = x0, py = cy;
        for (int i = 0; i < gEnvPlotCount; i++) {
            int idx = (start + i) % FOCUSLINK_ENV_PLOT_POINTS;
            int x = x0 + (x1 - x0) * i / (gEnvPlotCount - 1);
            float v = ((float)gEnvPlot[idx] - mid) * scale;
            int y = cy - (int)lroundf(v);
            if (y < y0 + 2) y = y0 + 2;
            if (y > y1 - 2) y = y1 - 2;
            if (i > 0) Paint_DrawLine(px, py, x, y, UI_BLUE, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
            px = x;
            py = y;
        }
    }

    char buf[32];
    if (s.environmentValid) {
        snprintf(buf, sizeof(buf), "ENV %.1f", s.environment);
    } else {
        strcpy(buf, "ENV --");
    }
    uiDrawInfoPill(120, 180, 160, 28, buf, &Font16, UI_TEXT, UI_CARD2);

    const char *motion;
    uint16_t motionColor = UI_MUTED;
    if (!s.motionValid) {
        motion = "IMU --";
    } else if (s.moving) {
        motion = "MOVE";
        motionColor = UI_BLUE;
    } else {
        motion = "STILL";
        motionColor = UI_GREEN;
    }
    uiDrawInfoPill(120, 208, 100, 22, motion, &Font12, motionColor, UI_CARD2);

    if (dv.batteryVolts > 1.0f) {
        snprintf(buf, sizeof(buf), "BAT %.2fV", dv.batteryVolts);
        uiDrawCentered(224, buf, &Font8, UI_MUTED, UI_BG);
    }
}

static void uiDrawHelp(void)
{
    uiDrawTitle("HELP");

    const int rows[5] = {80, 106, 132, 158, 184};
    const char *labels[5] = {
        "TAP  PAUSE", "2X  REST", "SWIPE  PAGE", "HOLD  SNOOZE", "DOWN  END"
    };

    for (int i = 0; i < 5; i++) {
        int y = rows[i];
        int cx = 54;
        Paint_DrawCircle(cx, y, 11, UI_CARD, DOT_PIXEL_1X1, DRAW_FILL_FULL);
        switch (i) {
            case 0:
                Paint_DrawCircle(cx, y, 4, UI_GREEN, DOT_PIXEL_1X1, DRAW_FILL_FULL);
                break;
            case 1:
                Paint_DrawCircle(cx - 5, y, 3, UI_GREEN, DOT_PIXEL_1X1, DRAW_FILL_FULL);
                Paint_DrawCircle(cx + 5, y, 3, UI_GREEN, DOT_PIXEL_1X1, DRAW_FILL_FULL);
                break;
            case 2:
                Paint_DrawLine(cx - 7, y - 3, cx + 7, y - 3, UI_GREEN, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
                Paint_DrawLine(cx - 7, y + 3, cx + 7, y + 3, UI_GREEN, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
                break;
            case 3:
                Paint_DrawCircle(cx, y, 6, UI_GREEN, DOT_PIXEL_2X2, DRAW_FILL_EMPTY);
                Paint_DrawCircle(cx, y, 2, UI_GREEN, DOT_PIXEL_1X1, DRAW_FILL_FULL);
                break;
            default:
                Paint_DrawLine(cx, y - 6, cx, y + 4, UI_GREEN, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
                Paint_DrawLine(cx - 4, y, cx, y + 4, UI_GREEN, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
                Paint_DrawLine(cx + 4, y, cx, y + 4, UI_GREEN, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
                break;
        }
        Paint_DrawString_EN(74, (UWORD)(y - 6), labels[i], &Font12, UI_TEXT, UI_BG);
    }

    uiDrawCentered(212, "FocusLink", &Font12, UI_GREEN, UI_BG);
}

static void uiRender(const SensorSnapshot &s, const StudyState &st, const DeviceState &dv,
                     uint32_t nowMs)
{
    UiPage page = (UiPage)gPage; // 本帧固定页面，避免主循环切页造成撕裂

    Paint_Clear(UI_BG);
    uiDrawShell(page);

    // HOME 主页的进度环：底环 + 彩色进度 + 端点光点。
    if (page == PAGE_HOME) {
        float p = uiRingProgress(st);
        if (p < 0.0f) p = 0.0f;
        if (p > 1.0f) p = 1.0f;
        uiDrawArc(120, 120, 104, -90.0f, 270.0f, UI_RING_BG, DOT_PIXEL_2X2);
        if (p > 0.002f) {
            uint16_t rc = uiRingColor(st, nowMs);
            uiDrawArc(120, 120, 104, -90.0f, -90.0f + 360.0f * p, rc, DOT_PIXEL_2X2);
            float a = (-90.0f + 360.0f * p) * 0.01745329252f;
            int ex = (int)(120.0f + 104.0f * cosf(a) + 0.5f);
            int ey = (int)(120.0f + 104.0f * sinf(a) + 0.5f);
            Paint_DrawCircle(ex, ey, 6, UI_CARD2, DOT_PIXEL_1X1, DRAW_FILL_FULL);
            Paint_DrawCircle(ex, ey, 3, rc, DOT_PIXEL_1X1, DRAW_FILL_FULL);
        }
    }

    switch (page) {
        case PAGE_HOME:   uiDrawHome(s, st, dv, nowMs); break;
        case PAGE_VITALS: uiDrawVitals(s, st, nowMs); break;
        case PAGE_ECG:    uiDrawEcg(s, st, nowMs); break;
        case PAGE_AIR:    uiDrawAir(s, dv); break;
        case PAGE_BREATH: uiDrawBreath(st, nowMs); break;
        case PAGE_HELP:   uiDrawHelp(); break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// 心电/环境缓冲与快照
// ---------------------------------------------------------------------------

static void uiDrainEcg(bool valid)
{
    for (;;) {
        int16_t sample;
        portENTER_CRITICAL(&gUiMux);
        if (gEcgTail == gEcgHead) {
            portEXIT_CRITICAL(&gUiMux);
            break;
        }
        sample = gEcgRing[gEcgTail];
        gEcgTail = (uint16_t)((gEcgTail + 1U) % FOCUSLINK_ECG_RING_SIZE);
        portEXIT_CRITICAL(&gUiMux);

        if (valid) {
            if (gEcgPlotCount < FOCUSLINK_ECG_PLOT_POINTS) {
                gEcgPlot[gEcgPlotCount++] = sample;
            } else {
                memmove(gEcgPlot, gEcgPlot + 1,
                        (FOCUSLINK_ECG_PLOT_POINTS - 1) * sizeof(int16_t));
                gEcgPlot[FOCUSLINK_ECG_PLOT_POINTS - 1] = sample;
            }
        }
    }
    if (!valid) gEcgPlotCount = 0;
}

static void uiUpdateEnvPlot(const SensorSnapshot &s)
{
    if (!s.environmentValid) return;
    gEnvPlot[gEnvPlotHead] = s.environment;
    gEnvPlotHead = (uint8_t)((gEnvPlotHead + 1U) % FOCUSLINK_ENV_PLOT_POINTS);
    if (gEnvPlotCount < FOCUSLINK_ENV_PLOT_POINTS) gEnvPlotCount++;
}

static void uiPushEcg(int value)
{
    portENTER_CRITICAL(&gUiMux);
    uint16_t next = (uint16_t)((gEcgHead + 1U) % FOCUSLINK_ECG_RING_SIZE);
    if (next != gEcgTail) {
        gEcgRing[gEcgHead] = (int16_t)value;
        gEcgHead = next;
    }
    portEXIT_CRITICAL(&gUiMux);
}

static void uiPublish(const SensorSnapshot &s, const StudyState &st, const DeviceState &dv)
{
    portENTER_CRITICAL(&gUiMux);
    gSnapSensor = s;
    gSnapStudy = st;
    gSnapDevice = dv;
    gSnapReady = true;
    portEXIT_CRITICAL(&gUiMux);
}

static void uiCopySnapshot(SensorSnapshot &s, StudyState &st, DeviceState &dv)
{
    portENTER_CRITICAL(&gUiMux);
    if (gSnapReady) {
        s = gSnapSensor;
        st = gSnapStudy;
        dv = gSnapDevice;
    } else {
        s = SensorSnapshot();
        memset(&st, 0, sizeof(st));
        st.phase = STUDY_IDLE;
        st.level = LEVEL_GREEN;
        memset(&dv, 0, sizeof(dv));
    }
    portEXIT_CRITICAL(&gUiMux);
}

// ---------------------------------------------------------------------------
// UI 渲染任务
// ---------------------------------------------------------------------------

static void uiTaskEntry(void *pv)
{
    (void)pv;
    for (;;) {
        uint32_t frameStart = millis();

        SensorSnapshot s;
        StudyState st;
        DeviceState dv;
        uiCopySnapshot(s, st, dv);

        uiDrainEcg(s.ecgValid);
        uiUpdateEnvPlot(s);

        uint32_t nowMs = millis();
        uiRender(s, st, dv, nowMs);
        LCD_1IN28_Display(gFrameBuffer);

        uint32_t spent = millis() - frameStart;
        if (spent < FOCUSLINK_UI_REFRESH_MS) {
            vTaskDelay(pdMS_TO_TICKS(FOCUSLINK_UI_REFRESH_MS - spent));
        } else {
            vTaskDelay(1);
        }
    }
}

// ---------------------------------------------------------------------------
// 电池
// ---------------------------------------------------------------------------

static void updateBattery(uint32_t nowMs, bool force)
{
    if (!force && sBatteryInit && (nowMs - sLastBatteryMs) < 500UL) return;
    sLastBatteryMs = nowMs;
    sBatteryInit = true;

    uint16_t pinMv = DEC_ADC_Read();
    float volts = (float)pinMv * BOARD_BAT_DIVIDER / 1000.0f;

    if (sBatteryVolts <= 0.1f || force) {
        sBatteryVolts = volts;
    } else {
        sBatteryVolts = sBatteryVolts * 0.8f + volts * 0.2f;
    }

    deviceState.batteryVolts = sBatteryVolts;
    deviceState.charging = false;

    if (sBatteryVolts < 1.0f) {
        deviceState.batteryPercent = 0;
        return;
    }
    float pct = (sBatteryVolts - 3.30f) / (4.20f - 3.30f) * 100.0f;
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 100.0f) pct = 100.0f;
    deviceState.batteryPercent = (uint8_t)(pct + 0.5f);
}

// ---------------------------------------------------------------------------
// 公开接口
// ---------------------------------------------------------------------------

void initDisplay()
{
    pinMode(BOARD_BAT_ADC_PIN, INPUT);
    analogReadResolution(12);

    memset(&deviceState, 0, sizeof(deviceState));

    // 触摸使用板载 I2C（GPIO6/7）。A 的绿/紫 MAX 板分别走 GPIO17/18、
    // GPIO21/33 两条独立总线，避免和触摸共用地址/引脚。
    gTouch.begin();
    Serial.printf("[UI] touch version=0x%02X info=%02X %02X %02X\n",
                  (unsigned)gTouch.data.version,
                  (unsigned)gTouch.data.versionInfo[0],
                  (unsigned)gTouch.data.versionInfo[1],
                  (unsigned)gTouch.data.versionInfo[2]);

    if (!psramInit()) {
        Serial.println("[UI] PSRAM init failed");
        while (true) delay(1000);
    }
    // 帧缓冲必须放内部 RAM：实测 PSRAM 帧缓冲在 SPI 刷屏/串口读取时会被读成 0，
    // 屏幕全黑；PSRAM 仍可用于其他大数据，但显示缓冲要用 MALLOC_CAP_INTERNAL。
    gFrameBuffer = (UWORD *)heap_caps_malloc(LCD_1IN28_WIDTH * LCD_1IN28_HEIGHT * sizeof(UWORD),
                                             MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!gFrameBuffer) {
        Serial.println("[UI] framebuffer alloc failed");
        while (true) delay(1000);
    }
    BlackImage = gFrameBuffer;

    if (DEV_Module_Init() != 0) {
        Serial.println("[UI] DEV_Module_Init failed");
        while (true) delay(1000);
    }
    LCD_1IN28_Init(HORIZONTAL);

    Paint_NewImage((UBYTE *)gFrameBuffer, LCD_1IN28.WIDTH, LCD_1IN28.HEIGHT, 0, UI_BG);
    Paint_SetScale(65);
    Paint_SetRotate(ROTATE_0);
    Paint_Clear(UI_BG);

    gPage = PAGE_HOME;
    sLastPhase = STUDY_IDLE;
    sLastEcgSeq = 0;

    memset(&gSnapSensor, 0, sizeof(gSnapSensor));
    memset(&gSnapStudy, 0, sizeof(gSnapStudy));
    gSnapStudy.phase = STUDY_IDLE;
    gSnapStudy.level = LEVEL_GREEN;
    memset(&gSnapDevice, 0, sizeof(gSnapDevice));
    gSnapReady = true;

    updateBattery(millis(), true);

    if (!sUiStarted) {
        BaseType_t ok = xTaskCreatePinnedToCore(uiTaskEntry, "FocusUI", 10240, nullptr, 2,
                                                nullptr, 0);
        sUiStarted = (ok == pdPASS);
        if (!sUiStarted) {
            Serial.println("[UI] UI task start failed");
            while (true) delay(1000);
        }
    }

    Serial.println("[UI] display ready");
}

// 主循环反复调用：把当前快照和新的心电采样发布给 UI 任务，并更新电池。
void updateDisplay()
{
    uint32_t nowMs = millis();

    updateBattery(nowMs, false);

    // 学习状态切换时自动切页：进入休息 -> 呼吸页；结束休息 -> 主页。
    if (studyState.phase != sLastPhase) {
        if (studyState.phase == STUDY_REST) {
            gPage = PAGE_BREATH;
        } else if (sLastPhase == STUDY_REST) {
            gPage = PAGE_HOME;
        }
        sLastPhase = studyState.phase;
    }

    SensorSnapshot s = getSensorSnapshot();
    uiPublish(s, studyState, deviceState);

    // 只在 A 产生新的心电采样时入队，避免重复绘制同一个点。
    if (s.ecgSamples != sLastEcgSeq) {
        sLastEcgSeq = s.ecgSamples;
        if (s.ecgValid) uiPushEcg(s.ecg);
    }
}

static void touchSingleAction()
{
    if (gPage == PAGE_HOME || gPage == PAGE_BREATH) {
        studyPrimaryAction();
    } else {
        gPage = PAGE_HOME;
    }
}

static void touchSwipeAction(int dx, int dy)
{
    if (abs(dx) > abs(dy)) {
        if (dx < 0) {
            gPage = (UiPage)(((int)gPage + 1) % (int)PAGE_COUNT);
        } else {
            gPage = (UiPage)(((int)gPage + (int)PAGE_COUNT - 1) % (int)PAGE_COUNT);
        }
    } else if (dy > 0) {
        if (gPage == PAGE_HOME) studyEndSession();
    }
}

// 主循环反复调用：主动轮询 CST816S 坐标，软件识别单击/双击/长按/滑动。
// 不依赖芯片的 gestureID（部分 CST816S 固件始终返回 NONE），也不依赖 INT 边沿。
void handleTouch()
{
    uint32_t now = millis();

    // 单击延后 350ms 确认，给双击留窗口；触摸仍按住时不派发。
    if (sTapPending && !sTouchActive && (now - sTapPendingMs) >= 350UL) {
        sTapPending = false;
        touchSingleAction();
    }

    if (now - sLastTouchPollMs < 8UL) return;
    sLastTouchPollMs = now;

    if (!gTouch.poll()) return;
    bool touching = (gTouch.data.points > 0);

    if (touching) {
        if (!sTouchActive) {
            sTouchActive = true;
            sTouchLongSent = false;
            sTouchStartMs = now;
            sTouchStartX = gTouch.data.x;
            sTouchStartY = gTouch.data.y;
        }
        sTouchLastX = gTouch.data.x;
        sTouchLastY = gTouch.data.y;
        int dx = abs(sTouchLastX - sTouchStartX);
        int dy = abs(sTouchLastY - sTouchStartY);
        if (!sTouchLongSent && (now - sTouchStartMs) >= 700UL && dx < 25 && dy < 25) {
            sTouchLongSent = true;
            sTapPending = false;
            studySnooze();
        }
    } else if (sTouchActive) {
        sTouchActive = false;
        uint32_t dur = now - sTouchStartMs;
        int dx = sTouchLastX - sTouchStartX;
        int dy = sTouchLastY - sTouchStartY;
        int adx = abs(dx);
        int ady = abs(dy);

        if (!sTouchLongSent) {
            if ((adx > 35 || ady > 35) && dur < 800UL) {
                sTapPending = false;
                touchSwipeAction(dx, dy);
            } else if (dur < 450UL && adx < 25 && ady < 25) {
                if (sTapPending && (now - sTapPendingMs) < 350UL) {
                    sTapPending = false;
                    studyToggleRest();
                } else {
                    sTapPending = true;
                    sTapPendingMs = now;
                }
            } else {
                sTapPending = false;
            }
        }
    }

    if (sTapPending && !sTouchActive && (now - sTapPendingMs) >= 350UL) {
        sTapPending = false;
        touchSingleAction();
    }
}
