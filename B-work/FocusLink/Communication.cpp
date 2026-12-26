#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ctype.h>
#include <math.h>
#include <string.h>

#include "Communication.h"
#include "StudyManager.h"
#include "WebPage.h"

/*
 * Communication.cpp —— 成员 C：ESP32 热点 + HTTP API
 * ----------------------------------------------------------------------------
 * 手环自己创建 FocusLink 热点，电脑访问 http://192.168.4.1/。
 * 手环仍然是计时和状态的数据源；电脑只负责展示、设置和报告归档。
 *
 * 端点：
 *   GET  /          电脑端网页（WebPage.h，由 web/index.html 生成）
 *   GET  /state     最新传感器/学习/设备/热点状态
 *   GET  /ecg       最近 200 个心电采样
 *   GET  /report    本次学习报告统计
 *   POST /control   {"action":"start|pause|resume|rest|end_rest|end|reset|snooze"}
 *   POST /settings  {"task":"...","focusMin":45,"restMin":10,"totalMin":120,
 *                    "hrMax":120,"hrvLow":30,"sedentaryMin":20}
 *
 * 注意：
 *   - WiFi 占用 ESP32-S3 的 ADC2，AD8232 必须走 ADS1115（A 负责）。
 *   - 这里不重新计时；所有时间/状态变化都来自 StudyManager。
 *   - 心率/HRV/久坐的判定也属于 StudyManager，这里只统计报告和转发。
 */

static const char* AP_SSID = "FocusLink";
static const char* AP_PASS = "focuslink123";

static WebServer server(80);

static const uint16_t ECG_BUFFER_SIZE = 200;
static int16_t sEcgBuffer[ECG_BUFFER_SIZE];
static uint16_t sEcgHead = 0;
static uint16_t sEcgCount = 0;
static uint32_t sLastSampleSeq = 0;

static StudyPhase sLastPhase = STUDY_IDLE;
static uint32_t sLastServerMs = 0;
static uint32_t sLastAverageMs = 0;

static float sHrSum = 0.0f;
static float sHrvSum = 0.0f;
static float sSpo2Sum = 0.0f;
static uint32_t sHrCount = 0;
static uint32_t sHrvCount = 0;
static uint32_t sSpo2Count = 0;

static float sRestBeforeHr = 0.0f;
static float sRestAfterHr = 0.0f;
static uint32_t sRestStartMs = 0;
static uint32_t sLastRestSec = 0;

static String jsonEscape(const char* src)
{
    String out;
    if (!src) return out;
    for (const char* p = src; *p; ++p) {
        unsigned char c = (unsigned char)*p;
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += (char)c;
                }
                break;
        }
    }
    return out;
}

static String f1(float v)
{
    if (isnan(v) || isinf(v)) return "0.0";
    return String(v, 1);
}

// 在扁平 JSON 中读取字符串字段（任务名等）。支持常见转义。
static bool jsonGetString(const String& body, const char* key, String& out)
{
    String k = String("\"") + key + "\"";
    int p = body.indexOf(k);
    if (p < 0) return false;
    int colon = body.indexOf(':', p + k.length());
    if (colon < 0) return false;
    int i = colon + 1;
    while (i < (int)body.length() && isspace((unsigned char)body[i])) ++i;
    if (i >= (int)body.length() || body[i] != '"') return false;
    ++i;
    out = "";
    while (i < (int)body.length()) {
        char c = body[i++];
        if (c == '"') return true;
        if (c == '\\') {
            if (i >= (int)body.length()) break;
            char e = body[i++];
            switch (e) {
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'u':
                    // 页面用 UTF-8 直接发送中文；这里只保证不破坏 JSON。
                    if (i + 4 <= (int)body.length()) { i += 4; out += '?'; }
                    break;
                default: out += e; break;
            }
        } else {
            out += c;
        }
    }
    return true;
}

static bool jsonGetNumber(const String& body, const char* key, float& out)
{
    String k = String("\"") + key + "\"";
    int p = body.indexOf(k);
    if (p < 0) return false;
    int colon = body.indexOf(':', p + k.length());
    if (colon < 0) return false;
    int i = colon + 1;
    while (i < (int)body.length() && isspace((unsigned char)body[i])) ++i;
    int start = i;
    while (i < (int)body.length()) {
        char c = body[i];
        if (c == ',' || c == '}' || c == ']' || isspace((unsigned char)c)) break;
        ++i;
    }
    if (i == start) return false;
    out = body.substring(start, i).toFloat();
    return true;
}

static void commResetStats()
{
    sHrSum = 0.0f;
    sHrvSum = 0.0f;
    sSpo2Sum = 0.0f;
    sHrCount = 0;
    sHrvCount = 0;
    sSpo2Count = 0;
    sRestBeforeHr = 0.0f;
    sRestAfterHr = 0.0f;
    sRestStartMs = 0;
    sLastRestSec = 0;
    sEcgHead = 0;
    sEcgCount = 0;
    sLastAverageMs = 0;
    sLastSampleSeq = sensorData.sampleSeq;
}

static String buildState()
{
    String j;
    j.reserve(1200);

    j += "{\"sensor\":{";
    j += "\"heartRate\":" + f1(sensorData.heartRate) + ",";
    j += "\"spo2\":" + f1(sensorData.spo2) + ",";
    j += "\"hrv\":" + f1(sensorData.hrv) + ",";
    j += "\"ecg\":" + String(sensorData.ecg) + ",";
    j += "\"environment\":" + String(sensorData.environment) + ",";
    j += "\"moving\":" + String(sensorData.moving ? "true" : "false") + ",";
    j += "\"motionValid\":" + String(sensorData.motionValid ? "true" : "false") + ",";
    j += "\"ecgValid\":" + String(sensorData.ecgValid ? "true" : "false") + ",";
    j += "\"ppgValid\":" + String(sensorData.ppgValid ? "true" : "false") + ",";
    j += "\"hrvValid\":" + String(sensorData.hrvValid ? "true" : "false") + ",";
    j += "\"environmentValid\":" + String(sensorData.environmentValid ? "true" : "false") + ",";
    j += "\"sampleSeq\":" + String((unsigned long)sensorData.sampleSeq);
    j += "},";

    j += "\"study\":{";
    j += "\"phase\":" + String((int)studyState.phase) + ",";
    j += "\"running\":" + String(studyState.running ? "true" : "false") + ",";
    j += "\"studyElapsedSec\":" + String((unsigned long)studyState.studyElapsedSec) + ",";
    j += "\"currentFocusSec\":" + String((unsigned long)studyState.currentFocusSec) + ",";
    j += "\"longestFocusSec\":" + String((unsigned long)studyState.longestFocusSec) + ",";
    j += "\"focusTargetSec\":" + String((unsigned long)studyState.focusTargetSec) + ",";
    j += "\"restRemainingSec\":" + String((unsigned long)studyState.restRemainingSec) + ",";
    j += "\"restTargetSec\":" + String((unsigned long)studyState.restTargetSec) + ",";
    j += "\"totalTargetSec\":" + String((unsigned long)studyState.totalTargetSec) + ",";
    j += "\"level\":" + String((int)studyState.level) + ",";
    j += "\"alertMask\":" + String((int)studyState.alertMask) + ",";
    j += "\"hrMaxBpm\":" + String((unsigned int)studyState.hrMaxBpm) + ",";
    j += "\"hrvLowMs\":" + String((unsigned int)studyState.hrvLowMs) + ",";
    j += "\"sedentarySec\":" + String((unsigned long)studyState.sedentarySec) + ",";
    j += "\"ignoredCount\":" + String((unsigned int)studyState.ignoredCount) + ",";
    j += "\"completedRests\":" + String((unsigned int)studyState.completedRests) + ",";
    j += "\"snoozeRemainingSec\":" + String((unsigned long)studyState.snoozeRemainingSec) + ",";
    j += "\"taskName\":\"" + jsonEscape(studyState.taskName) + "\"";
    j += "},";

    j += "\"device\":{";
    j += "\"batteryVolts\":" + f1(deviceState.batteryVolts) + ",";
    j += "\"batteryPercent\":" + String((unsigned int)deviceState.batteryPercent) + ",";
    j += "\"charging\":" + String(deviceState.charging ? "true" : "false");
    j += "},";

    j += "\"wifi\":{";
    j += "\"ssid\":\"" + String(AP_SSID) + "\",";
    j += "\"ip\":\"" + WiFi.softAPIP().toString() + "\",";
    j += "\"clients\":" + String((unsigned int)WiFi.softAPgetStationNum());
    j += "}}";

    return j;
}

static String buildEcg()
{
    String j;
    j.reserve(1400);
    j += "{\"samples\":[";
    for (uint16_t i = 0; i < sEcgCount; ++i) {
        uint16_t idx = (sEcgHead + ECG_BUFFER_SIZE - sEcgCount + i) % ECG_BUFFER_SIZE;
        if (i) j += ",";
        j += String((int)sEcgBuffer[idx]);
    }
    j += "]}";
    return j;
}

static String buildReport()
{
    float avgHr = sHrCount ? (sHrSum / (float)sHrCount) : 0.0f;
    float avgHrv = sHrvCount ? (sHrvSum / (float)sHrvCount) : 0.0f;
    float avgSpo2 = sSpo2Count ? (sSpo2Sum / (float)sSpo2Count) : 0.0f;

    String j;
    j.reserve(600);
    j += "{";
    j += "\"studyElapsedSec\":" + String((unsigned long)studyState.studyElapsedSec) + ",";
    j += "\"longestFocusSec\":" + String((unsigned long)studyState.longestFocusSec) + ",";
    j += "\"completedRests\":" + String((unsigned int)studyState.completedRests) + ",";
    j += "\"ignoredCount\":" + String((unsigned int)studyState.ignoredCount) + ",";
    j += "\"averageHeartRate\":" + f1(avgHr) + ",";
    j += "\"averageHrv\":" + f1(avgHrv) + ",";
    j += "\"averageSpo2\":" + f1(avgSpo2) + ",";
    j += "\"restBeforeHr\":" + f1(sRestBeforeHr) + ",";
    j += "\"restAfterHr\":" + f1(sRestAfterHr) + ",";
    j += "\"lastRestDurationSec\":" + String((unsigned long)sLastRestSec) + ",";
    j += "\"taskName\":\"" + jsonEscape(studyState.taskName) + "\",";
    j += "\"focusTargetSec\":" + String((unsigned long)studyState.focusTargetSec) + ",";
    j += "\"totalTargetSec\":" + String((unsigned long)studyState.totalTargetSec) + ",";
    j += "\"phase\":" + String((int)studyState.phase);
    j += "}";
    return j;
}

static void handleRoot()
{
    server.send_P(200, "text/html; charset=utf-8", FOCUSLINK_WEB_PAGE);
}

static void handleState()
{
    server.send(200, "application/json", buildState());
}

static void handleEcg()
{
    server.send(200, "application/json", buildEcg());
}

static void handleReport()
{
    server.send(200, "application/json", buildReport());
}

static void handleControl()
{
    String body = server.arg("plain");
    if (body.length() == 0) body = server.arg("action");
    String action;
    if (!jsonGetString(body, "action", action)) {
        action = body;
        action.trim();
    }

    if (action.length() == 0) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing action\"}");
        return;
    }

    bool ok = true;
    if (action == "start") {
        if (studyState.phase == STUDY_IDLE ||
            (studyState.phase == STUDY_FOCUS && !studyState.running) ||
            studyState.phase == STUDY_REST) {
            studyPrimaryAction();
        }
    } else if (action == "pause") {
        if (studyState.phase == STUDY_FOCUS && studyState.running) studyPrimaryAction();
    } else if (action == "resume") {
        if (studyState.phase == STUDY_FOCUS && !studyState.running) studyPrimaryAction();
        else if (studyState.phase == STUDY_REST) studyPrimaryAction();
    } else if (action == "rest") {
        if (studyState.phase != STUDY_REST) studyToggleRest();
    } else if (action == "end_rest") {
        if (studyState.phase == STUDY_REST) studyPrimaryAction();
    } else if (action == "end") {
        if (studyState.phase != STUDY_IDLE) studyEndSession();
    } else if (action == "reset") {
        studyReset();
        commResetStats();
    } else if (action == "snooze") {
        studySnooze();
    } else if (action == "toggle") {
        studyPrimaryAction();
    } else if (action == "toggle_rest") {
        studyToggleRest();
    } else {
        ok = false;
    }

    if (ok) {
        server.send(200, "application/json", "{\"ok\":true}");
    } else {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"unknown action\"}");
    }
}

static void handleSettings()
{
    String body = server.arg("plain");
    String task;
    float focusMin = 0, restMin = 0, totalMin = 0;
    float hrMax = 0, hrvLow = 0, sedentaryMin = 0;

    bool hasTask = jsonGetString(body, "task", task);
    bool hasFocus = jsonGetNumber(body, "focusMin", focusMin);
    bool hasRest = jsonGetNumber(body, "restMin", restMin);
    bool hasTotal = jsonGetNumber(body, "totalMin", totalMin);
    bool hasHrMax = jsonGetNumber(body, "hrMax", hrMax);
    bool hasHrvLow = jsonGetNumber(body, "hrvLow", hrvLow);
    bool hasSedentary = jsonGetNumber(body, "sedentaryMin", sedentaryMin);

    // 保证 StudyManager 已初始化；若已有会话则不会被 studyBegin 重置。
    if (studyState.hrMaxBpm == 0) studyBegin();

    if (hasTask && task.length() > 0) {
        studySetTaskName(task.c_str());
    }

    if (hasFocus || hasRest || hasTotal) {
        uint32_t focus = hasFocus ? (uint32_t)lroundf(focusMin * 60.0f) : studyState.focusTargetSec;
        uint32_t rest = hasRest ? (uint32_t)lroundf(restMin * 60.0f) : studyState.restTargetSec;
        uint32_t total = hasTotal ? (uint32_t)lroundf(totalMin * 60.0f) : studyState.totalTargetSec;
        studySetTargets(focus, rest, total);
    }

    if (hasHrMax || hasHrvLow || hasSedentary) {
        uint16_t newHrMax = hasHrMax ? (uint16_t)lroundf(hrMax) : studyState.hrMaxBpm;
        uint16_t newHrvLow = hasHrvLow ? (uint16_t)lroundf(hrvLow) : studyState.hrvLowMs;
        uint32_t newSedentary = hasSedentary
            ? (uint32_t)lroundf(sedentaryMin * 60.0f)
            : studyState.sedentarySec;
        studySetThresholds(newHrMax, newHrvLow, newSedentary);
    }

    server.send(200, "application/json", "{\"ok\":true}");
}

void initCommunication()
{
    WiFi.mode(WIFI_AP);
    bool apOk = WiFi.softAP(AP_SSID, AP_PASS);

    server.on("/", HTTP_GET, handleRoot);
    server.on("/state", HTTP_GET, handleState);
    server.on("/ecg", HTTP_GET, handleEcg);
    server.on("/report", HTTP_GET, handleReport);
    server.on("/control", HTTP_POST, handleControl);
    server.on("/settings", HTTP_POST, handleSettings);
    server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
    server.onNotFound([]() {
        server.send(404, "text/plain", "not found");
    });
    server.begin();

    sLastServerMs = millis();
    sLastAverageMs = millis();
    sLastPhase = studyState.phase;
    sLastSampleSeq = sensorData.sampleSeq;

    Serial.println();
    Serial.println("=== FocusLink WiFi/HTTP ===");
    if (apOk) {
        Serial.print("AP SSID: "); Serial.println(AP_SSID);
        Serial.print("AP PASS: "); Serial.println(AP_PASS);
        Serial.print("Open: http://"); Serial.println(WiFi.softAPIP());
    } else {
        Serial.println("AP start failed");
    }
    Serial.println("============================");
}

void updateCommunication()
{
    uint32_t now = millis();

    if (now - sLastServerMs >= 2UL) {
        sLastServerMs = now;
        server.handleClient();
    }

    // 心电环形缓冲：A 每产生一个新样本，sampleSeq 递增。
    if (sensorData.sampleSeq != sLastSampleSeq) {
        sLastSampleSeq = sensorData.sampleSeq;
        if (sensorData.ecgValid) {
            sEcgBuffer[sEcgHead] = sensorData.ecg;
            sEcgHead = (sEcgHead + 1) % ECG_BUFFER_SIZE;
            if (sEcgCount < ECG_BUFFER_SIZE) sEcgCount++;
        }
    }

    // 记录休息前后的心率与休息时长（只记录最近一次休息）。
    StudyPhase phase = studyState.phase;
    if (phase != sLastPhase) {
        bool hrValid = (sensorData.ppgValid || sensorData.ecgValid);
        if (sLastPhase == STUDY_IDLE && phase == STUDY_FOCUS) {
            commResetStats();
        }
        if (sLastPhase == STUDY_FOCUS && phase == STUDY_REST) {
            sRestStartMs = now;
            sRestBeforeHr = hrValid ? sensorData.heartRate : 0.0f;
        }
        if (sLastPhase == STUDY_REST && phase == STUDY_FOCUS) {
            sRestAfterHr = hrValid ? sensorData.heartRate : 0.0f;
            if (sRestStartMs != 0) sLastRestSec = (now - sRestStartMs) / 1000UL;
        }
        sLastPhase = phase;
    }

    // 1 Hz 平均心率/HRV/血氧；只在对应有效位为真时累加。
    if (now - sLastAverageMs >= 1000UL) {
        sLastAverageMs = now;
        if ((sensorData.ppgValid || sensorData.ecgValid) && sensorData.heartRate > 0) {
            sHrSum += sensorData.heartRate;
            sHrCount++;
        }
        if (sensorData.hrvValid && sensorData.hrv > 0) {
            sHrvSum += sensorData.hrv;
            sHrvCount++;
        }
        if (sensorData.ppgValid && sensorData.spo2 > 0) {
            sSpo2Sum += sensorData.spo2;
            sSpo2Count++;
        }
    }
}
