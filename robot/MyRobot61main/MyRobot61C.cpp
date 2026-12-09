/*
 * MyRobot61C.cpp
 * מסך עגול GC9A01 - פרצוף מצמצם
 */

#include "MyRobot61C.h"

MyRobot61C::MyRobot61C(Arduino_GFX *gfx) {
    tft = gfx;
}

void MyRobot61C::init() {
    tft->begin();
    tft->setRotation(0);
    drawHead();
    drawEyes(100);

    // תזמון מצמוץ ראשון
    _nextBlink = millis() + random(1200, 3500);
}

void MyRobot61C::update() {
    unsigned long now = millis();

    if (!_blinking) {
        // המתן לזמן המצמוץ הבא
        if (now >= _nextBlink) {
            _blinking = true;
            _blinkDir = -8; // התחל לסגור
            _lastBlink = now;
        }
        return;
    }

    // אנימציית מצמוץ
    if (now - _lastBlink < 35) return;
    _lastBlink = now;

    _openness += _blinkDir;

    if (_openness <= 0) {
        _openness = 0;
        _blinkDir = 8; // התחל לפתוח
        delay(120);    // עצור רגע עם עיניים סגורות
    }

    if (_openness >= 100) {
        _openness = 100;
        _blinking = false;
        _nextBlink = millis() + random(1200, 3500);
    }

    drawEyes(_openness);
}

void MyRobot61C::drawHead() {
    tft->fillScreen(BLACK);
    tft->fillCircle(HEAD_X, HEAD_Y, HEAD_R, YELLOW);
    drawSmile(50, 6);
    drawNose();
    drawEyebrows();
}

void MyRobot61C::drawSmile(int radius, int thickness) {
    int mouth_cx = HEAD_X;
    int mouth_cy = HEAD_Y + 20;

    float startAngle = 20;
    float endAngle   = 160;

    for (int t = 0; t < thickness; t++) {
        float r = radius - t;
        int prevX = mouth_cx + cos(startAngle * DEG_TO_RAD) * r;
        int prevY = mouth_cy + sin(startAngle * DEG_TO_RAD) * r;

        for (float angle = startAngle; angle <= endAngle; angle += 1) {
            int x = mouth_cx + cos(angle * DEG_TO_RAD) * r;
            int y = mouth_cy + sin(angle * DEG_TO_RAD) * r;
            tft->drawLine(prevX, prevY, x, y, BLACK);
            prevX = x;
            prevY = y;
        }
    }
}

void MyRobot61C::drawNose() {
    int nose_x = HEAD_X;
    int nose_y = HEAD_Y - 10;
    int nose_h = 14;

    tft->fillTriangle(
        nose_x, nose_y,
        nose_x - 6, nose_y + nose_h,
        nose_x + 6, nose_y + nose_h,
        BLACK
    );
}

void MyRobot61C::drawEyebrows() {
    int browRadius = 19;
    int thickness  = 3;
    int offsetY    = 8;

    // גבה שמאל
    int cxL = L_EYE_X - 3;
    int cyL = EYE_Y - offsetY;
    for (int t = 0; t < thickness; t++) {
        int r = browRadius - t;
        int prevX = cxL + cos(180 * DEG_TO_RAD) * r;
        int prevY = cyL + sin(180 * DEG_TO_RAD) * r;
        for (int angle = 180; angle <= 300; angle++) {
            int x = cxL + cos(angle * DEG_TO_RAD) * r;
            int y = cyL + sin(angle * DEG_TO_RAD) * r;
            tft->drawLine(prevX, prevY, x, y, BLACK);
            prevX = x;
            prevY = y;
        }
    }

    // גבה ימין
    int cxR = R_EYE_X + 3;
    int cyR = EYE_Y - offsetY;
    for (int t = 0; t < thickness; t++) {
        int r = browRadius - t;
        int prevX = cxR + cos(240 * DEG_TO_RAD) * r;
        int prevY = cyR + sin(240 * DEG_TO_RAD) * r;
        for (int angle = 240; angle <= 360; angle++) {
            int x = cxR + cos(angle * DEG_TO_RAD) * r;
            int y = cyR + sin(angle * DEG_TO_RAD) * r;
            tft->drawLine(prevX, prevY, x, y, BLACK);
            prevX = x;
            prevY = y;
        }
    }
}

void MyRobot61C::drawEyes(int openness) {
    int cover = map(100 - constrain(openness, 0, 100), 0, 100, 0, 2 * EYE_R);

    // עין שמאל
    tft->fillCircle(L_EYE_X, EYE_Y, EYE_R, WHITE);
    int pupilR = map(openness, 0, 100, 0, PUPIL_R);
    if (pupilR > 0) tft->fillCircle(L_EYE_X, EYE_Y, pupilR, BLACK);
    if (cover > 0)
        tft->fillRect(L_EYE_X - EYE_R, EYE_Y - EYE_R, 2 * EYE_R + 1, cover, YELLOW);

    // עין ימין
    tft->fillCircle(R_EYE_X, EYE_Y, EYE_R, WHITE);
    if (pupilR > 0) tft->fillCircle(R_EYE_X, EYE_Y, pupilR, BLACK);
    if (cover > 0)
        tft->fillRect(R_EYE_X - EYE_R, EYE_Y - EYE_R, 2 * EYE_R + 1, cover, YELLOW);
}