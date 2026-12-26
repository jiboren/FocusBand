#ifndef FOCUSLINK_STUDYMANAGER_H
#define FOCUSLINK_STUDYMANAGER_H

#include "DataTypes.h"

/*
 * StudyManager.h —— 成员 C 的公开接口
 * ----------------------------------------------------------------------------
 * 主循环调用：
 *   updateStudyState();   // 初始化（首次调用）+ 按 millis() 推进计时/状态
 *
 * 成员 B 的 handleTouch() 会直接调用下面三个交互函数：
 *   studyPrimaryAction(); // 单击：开始/暂停；休息中则结束休息
 *   studyToggleRest();    // 双击：开始/结束休息
 *   studySnooze();        // 长按：黄/红提醒时稍后提醒一次
 *
 * 成员 C 的 Communication.cpp 可以调用：
 *   studyBegin(); studyReset(); studySetTargets(); studySetTaskName();
 *
 * 手环是计时与状态的唯一来源。成员 C 可以在这里加入 HRV/心率/久坐等
 * 可解释规则，但请保留上述函数名和 studyState 的字段。
 */

void updateStudyState();

void studyBegin();
void studyReset();
void studySetTargets(uint32_t focusSec, uint32_t restSec, uint32_t totalSec);
void studySetTaskName(const char* name);
void studyPrimaryAction();
void studyToggleRest();
void studySnooze();
void studyEndSession();   // 结束本次学习但保留统计，供 PC 生成报告

uint8_t studyMode();
uint32_t studySession(); // Pair with boot to identify a single timer session.
bool studyWebCommand(const char*,const char*,const char*);
#endif // FOCUSLINK_STUDYMANAGER_H
