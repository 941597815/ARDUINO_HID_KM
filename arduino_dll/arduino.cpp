// ArduinoHID.cpp
#include <cstring>
#include <thread>
#include <chrono>
#include <vector>
#include "hidapi.h"
#include <Windows.h>
#pragma comment(lib, "winmm.lib")
struct TimeHelper { TimeHelper() { timeBeginPeriod(1); } ~TimeHelper() { timeEndPeriod(1); } };
static TimeHelper _th;

#ifdef _WIN32
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C"
#endif

static hid_device* g_dev = nullptr;

/* ---------- 小工具 ---------- */
static void delay1ms() {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
// 精确延时（毫秒级，可改为微秒）
static void precise_delay(double ms)
{
    using clock = std::chrono::steady_clock;
    const auto target = clock::now() +
        std::chrono::microseconds(static_cast<int64_t>(ms * 1000));

    // 1. 先让出 CPU，直到离目标 < 200 µs
    while (true)
    {
        auto left = std::chrono::duration<double, std::micro>(target - clock::now()).count();
        if (left <= 200.0) break;            // 进入忙等阶段
        if (left > 1000.0)
            std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int64_t>(left * 0.75)));
        else
            std::this_thread::yield();       // 让出时间片
    }

    // 2. 忙等直到精确时刻
    while (clock::now() < target) { /* spin */ }
}

static bool send_cmd(const char* txt) {
    if (!g_dev) return false;
    uint8_t buf[64] = { 0 };
    buf[0] = 0;   // Report ID
    snprintf(reinterpret_cast<char*>(buf + 1), sizeof(buf) - 1, "%s\n", txt);
    int r = hid_write(g_dev, buf, 64);
    //delay1ms();   // 固定 1 ms
    precise_delay(1);
    return r != -1;
}

/* ---------- 通用 ---------- */
EXPORT bool HID_Open(unsigned short vid, unsigned short pid) {
    return hid_init() == 0 && (g_dev = hid_open(vid, pid, nullptr)) != nullptr;
}

EXPORT bool ReleaseAll() {
    return send_cmd("RELEASE_ALL");
}

EXPORT void HID_Close() {
    if (g_dev) {
        ReleaseAll();
        hid_close(g_dev);
        g_dev = nullptr;
    }
    hid_exit();
}

/* ---------- 鼠标 ---------- */
EXPORT bool Mouse_Move(int x, int y) {
    if (x == 0 && y == 0) return true;

    while (std::abs(x) > 127 || std::abs(y) > 127) {
        int step_x = 0;
        int step_y = 0;

        if (std::abs(x) > 127) {
            step_x = (x > 0) ? 127 : -127;
            x -= step_x;
        }
        if (std::abs(y) > 127) {
            step_y = (y > 0) ? 127 : -127;
            y -= step_y;
        }

        char buf[64];
        snprintf(buf, sizeof(buf), "MOVE:%d,%d,0", step_x, step_y);
        if (!send_cmd(buf)) return false;   
    }

    // 剩余尾量
    char tail[64];
    snprintf(tail, sizeof(tail), "MOVE:%d,%d,0", x, y);
    return send_cmd(tail);
}

EXPORT bool Mouse_Wheel(int a) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "MOVE:0,0,%d", a);
    return send_cmd(tmp);
}

EXPORT bool Mouse_Press(const char* btn) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "MOUSE_BTN:%s:PRESS", btn);
    return send_cmd(tmp);
}

EXPORT bool Mouse_Release(const char* btn) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "MOUSE_BTN:%s:RELEASE", btn);
    return send_cmd(tmp);
}

EXPORT bool Mouse_Click(const char* btn) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "MOUSE_BTN:%s:CLICK", btn);
    return send_cmd(tmp);
}

/* 拖拽：x1,y1 → x2,y2，按键名，步数，步间延时(ms) */
EXPORT bool Mouse_Drag(int x1, int y1, int x2, int y2,
    const char* btn, int steps, int delay_ms) {
    if (!Mouse_Move(x1, y1)) return false;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!Mouse_Press(btn)) return false;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    float dx = float(x2 - x1) / steps;
    float dy = float(y2 - y1) / steps;
    for (int i = 0; i < steps; ++i) {
        if (!Mouse_Move(int(dx + 0.5f), int(dy + 0.5f))) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    return Mouse_Release(btn);
}

/* ---------- 键盘 ---------- */
EXPORT bool Key_Press(const char* key) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "KEY:%s:PRESS", key);
    return send_cmd(tmp);
}

EXPORT bool Key_Release(const char* key) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "KEY:%s:RELEASE", key);
    return send_cmd(tmp);
}

EXPORT bool Key_Click(const char* key) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "KEY:%s:CLICK", key);
    return send_cmd(tmp);
}

EXPORT bool Key_Type(const char* text) {
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "TYPE:%s", text);
    return send_cmd(tmp);
}

/* 组合键：传入字符串数组，数量，按键间延时(ms) */
EXPORT bool Key_Hotkey(const char** keys, int count, int delay_ms) {
    for (int i = 0; i < count; ++i) {
        if (!Key_Press(keys[i])) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    for (int i = count - 1; i >= 0; --i) {
        if (!Key_Release(keys[i])) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    return true;
}