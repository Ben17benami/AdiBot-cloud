#pragma once
#include <Arduino_GFX_Library.h>
#include <XPT2046_Touchscreen.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "time.h"

class MyRobot61B {
public:
    MyRobot61B(Arduino_GFX *gfx);

    void init();
    void update();
    void setReminder(const String &txt);
    void addReminder(int year, int month, int day, int hour, int minute, const String &txt);
    void dismissPopup();

    bool isPopupActive() const { return popupActive; }

private:
    Arduino_GFX *tft;
    XPT2046_Touchscreen ts = XPT2046_Touchscreen(22);
    
    struct Reminder {
        String text = "";
        bool active = false;
        bool triggered = false;
        int year = 0;
        int month = 0;
        int day = 0;
        int hour = 0;
        int minute = 0;
    };

    Reminder reminders[10];
    int reminderCount = 0;
    int activeReminderIndex = -1;

    unsigned long lastWeatherUpdate = 0;
    unsigned long lastReminderCheck = 0;
    String lastTemp = "-- C";
    String weatherCondition = "Clear";  // ✅ NEW
    String lastTimeString = "";

    bool popupActive = false;
    String popupText = "";
    
    void updateWeather();
    void drawDashboard();
    void updateTimeOnly();
    void checkReminders();
    void showBigReminderPopup(const String &msg);
    void splitLinesSmart(const String &txt, String lines[], int &nLines, int maxWidth);
    void getTouchPoint(int16_t &x, int16_t &y);
    
    // ✅ NEW: פונקציות מיון ומזג אויר
    void sortRemindersByDate();
    static int compareReminders(const void* a, const void* b);
    long reminderToTimestamp(const Reminder& r);
    void drawWeatherIcon(int x, int y, const String& condition);  // ✅ NEW
};