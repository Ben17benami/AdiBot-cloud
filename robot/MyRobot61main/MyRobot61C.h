#pragma once
#include <Arduino_GFX_Library.h>
#include <math.h>

class MyRobot61C {
public:
    MyRobot61C(Arduino_GFX *gfx);
    void init();
    void update(); // קריאה מה-loop

private:
    Arduino_GFX *tft;

    // קואורדינטות פרצוף
    static const int HEAD_X = 120;
    static const int HEAD_Y = 120;
    static const int HEAD_R = 120;

    static const int L_EYE_X = 78;
    static const int R_EYE_X = 162;
    static const int EYE_Y   = 88;
    static const int EYE_R   = 18;
    static const int PUPIL_R = 8;

    // צבעים
    static const uint16_t BLACK  = 0x0000;
    static const uint16_t WHITE  = 0xFFFF;
    static const uint16_t YELLOW = 0xFFE0;

    // אנימציה
    int  _openness = 100;
    int  _blinkDir = -8;
    bool _blinking = false;
    unsigned long _lastBlink = 0;
    unsigned long _nextBlink = 0;

    void drawHead();
    void drawSmile(int radius, int thick);
    void drawNose();
    void drawEyebrows();
    void drawEyes(int openness);
};