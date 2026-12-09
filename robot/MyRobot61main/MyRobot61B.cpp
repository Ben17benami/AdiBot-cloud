#include "MyRobot61B.h"
#include "secrets.h"   // OpenWeather key (not in Git - see secrets.example.h)

const char* apiKey = SECRET_OPENWEATHER_API_KEY;
const char* city   = "Jerusalem";

const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 2 * 3600;
const int daylightOffset_sec = 3600;

#define BLACK 0x0000
#define WHITE 0xFFFF
#define RED   0xF800
#define GREEN 0x07E0
#define BLUE  0x001F
#define CYAN  0x07FF
#define YELLOW 0xFFE0
#define MAGENTA 0xF81F
#define ORANGE 0xFD20
#define PINK 0xFE19
#define PURPLE 0x8010
#define DARK_GREY 0x4208
#define LIGHT_GREY 0xC618
#define LIME 0x87E0
#define SKY_BLUE 0x867D
#define BEIGE 0xC618      // בז' כהה יותר
#define BROWN 0x8200      // חום

#define TIME_LABEL_X 10
#define TIME_VALUE_X 70
#define TIME_Y       90
#define TIME_W       160
#define TIME_H       30

#define CLOSE_BTN_X  140
#define CLOSE_BTN_Y  240
#define CLOSE_BTN_W  200
#define CLOSE_BTN_H  50

SPIClass hspi(HSPI);

MyRobot61B::MyRobot61B(Arduino_GFX *gfx) {
    tft = gfx;
    reminderCount = 0;
    activeReminderIndex = -1;
}

void MyRobot61B::init() {
    SPI.begin(14, -1, 13, 22); 
    tft->begin();
    tft->setRotation(1);
    tft->fillScreen(BLACK);

    ts.begin();
    ts.setRotation(1);

    pinMode(-1, INPUT_PULLUP); 

    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    updateWeather();
    lastWeatherUpdate = millis();
    drawDashboard();
}

void MyRobot61B::getTouchPoint(int16_t &x, int16_t &y) {
    if (!ts.touched()) {
        x = -1;
        y = -1;
        return;
    }
    
    TS_Point p = ts.getPoint();
    
    x = map(p.x, 200, 3800, 0, 480);
    y = map(p.y, 200, 3800, 0, 320);
    
    x = constrain(x, 0, 479);
    y = constrain(y, 0, 319);
    
    Serial.printf("Touch RAW: x=%d y=%d → PIXEL: x=%d y=%d\n", p.x, p.y, x, y);
}

void MyRobot61B::update() {
    unsigned long now = millis();
    static unsigned long popupStartTime = 0;

    if (popupActive) {
        if (now - popupStartTime > 5000) {
            Serial.println("Auto-closing popup after 5 seconds");
            dismissPopup();
        }
        return;
    }

    if (now - lastReminderCheck > 5000) {
        checkReminders();
        lastReminderCheck = now;
    }

    static unsigned long lastClockUpdate = 0;
    if (now - lastClockUpdate > 1000) {
        updateTimeOnly();
        lastClockUpdate = now;
    }
    
    if (!popupActive) popupStartTime = now;
}

void MyRobot61B::setReminder(const String &txt) {
    if (reminderCount < 10) {
        reminders[reminderCount] = { txt, false, false, 0, 0, 0, 0, 0 };
        reminderCount++;
    } else {
        reminders[9] = { txt, false, false, 0, 0, 0, 0, 0 };
    }

    sortRemindersByDate();
    drawDashboard();
}

void MyRobot61B::addReminder(int year, int month, int day, int hour, int minute, const String &txt) {
    if (reminderCount < 10) {
        reminders[reminderCount] = { txt, true, false, year, month, day, hour, minute };
        reminderCount++;
    } else {
        reminders[9] = { txt, true, false, year, month, day, hour, minute };
    }

    Serial.printf("✅ Reminder added: %s for %02d/%02d/%d %02d:%02d\n",
                  txt.c_str(), day, month, year, hour, minute);

    sortRemindersByDate();
    drawDashboard();
}

void MyRobot61B::checkReminders() {
    if (popupActive) return;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) return;

    int Y = timeinfo.tm_year + 1900;
    int M = timeinfo.tm_mon + 1;
    int D = timeinfo.tm_mday;
    int hh = timeinfo.tm_hour;
    int mm = timeinfo.tm_min;

    static int lastMinute = -1;
    if (mm != lastMinute) {
        Serial.printf("⏰ Time: %02d/%02d/%d %02d:%02d - Checking %d reminders\n", 
                     D, M, Y, hh, mm, reminderCount);
        lastMinute = mm;
    }

    for (int i = 0; i < reminderCount; i++) {
        if (!reminders[i].active || reminders[i].triggered) continue;

        if (reminders[i].year == Y && 
            reminders[i].month == M && 
            reminders[i].day == D && 
            reminders[i].hour == hh && 
            reminders[i].minute == mm) {

            Serial.println("🔔🔔🔔 REMINDER TRIGGERED! 🔔🔔🔔");
            Serial.println("Text: " + reminders[i].text);
            
            reminders[i].triggered = true;
            activeReminderIndex = i;
            
            String msg = reminders[i].text + "\n\n" +
                         String(D) + "/" + String(M) + "/" + String(Y) +
                         " at " + String(hh) + ":" +
                         (mm < 10 ? "0" : "") + String(mm);

            showBigReminderPopup(msg);
            break;
        }
    }
}

void MyRobot61B::showBigReminderPopup(const String &msg) {
    popupActive = true;
    tft->fillScreen(WHITE);

    tft->setTextColor(BLUE);
    tft->setTextSize(4);
    tft->setCursor(100, 40);
    tft->print("REMINDER");

    tft->setTextColor(BLACK); 
    tft->setTextSize(2);
    
    String lines[10];
    int numLines = 0;
    splitLinesSmart(msg, lines, numLines, 440);
    
    int y = 120;
    for (int i = 0; i < numLines && i < 6; i++) {
        tft->setCursor(30, y);
        tft->print(lines[i]);
        y += 30;
    }

    tft->setTextSize(1);
    tft->setTextColor(GREEN);
    tft->setCursor(150, 290);
    tft->print("Closing automatically in 5s...");
}

void MyRobot61B::drawWeatherIcon(int x, int y, const String& condition) {
    String cond = condition;
    cond.toLowerCase();
    
    if (cond.indexOf("clear") >= 0 || cond.indexOf("sunny") >= 0) {
        tft->fillCircle(x, y, 12, YELLOW);
        for (int i = 0; i < 8; i++) {
            float angle = i * 45 * 3.14159 / 180;
            int x1 = x + cos(angle) * 15;
            int y1 = y + sin(angle) * 15;
            int x2 = x + cos(angle) * 20;
            int y2 = y + sin(angle) * 20;
            tft->drawLine(x1, y1, x2, y2, YELLOW);
        }
    }
    else if (cond.indexOf("cloud") >= 0 || cond.indexOf("overcast") >= 0) {
        tft->fillCircle(x, y-3, 10, 0x7BEF);
        tft->fillCircle(x-10, y+3, 8, 0x7BEF);
        tft->fillCircle(x+10, y+3, 8, 0x7BEF);
        tft->fillRect(x-10, y, 20, 8, 0x7BEF);
    }
    else if (cond.indexOf("rain") >= 0 || cond.indexOf("drizzle") >= 0) {
        tft->fillCircle(x, y-8, 10, 0x7BEF);
        tft->fillCircle(x-10, y-2, 8, 0x7BEF);
        tft->fillCircle(x+10, y-2, 8, 0x7BEF);
        tft->fillRect(x-10, y-5, 20, 5, 0x7BEF);
        tft->drawLine(x-8, y+5, x-8, y+15, BLUE);
        tft->drawLine(x, y+5, x, y+15, BLUE);
        tft->drawLine(x+8, y+5, x+8, y+15, BLUE);
    }
    else if (cond.indexOf("thunder") >= 0 || cond.indexOf("storm") >= 0) {
        tft->fillCircle(x, y-8, 10, 0x39E7);
        tft->fillCircle(x-10, y-2, 8, 0x39E7);
        tft->fillCircle(x+10, y-2, 8, 0x39E7);
        tft->drawLine(x, y, x-5, y+8, YELLOW);
        tft->drawLine(x-5, y+8, x+2, y+8, YELLOW);
        tft->drawLine(x+2, y+8, x-3, y+16, YELLOW);
    }
    else if (cond.indexOf("snow") >= 0) {
        tft->fillCircle(x, y-8, 10, 0xCE79);
        tft->fillCircle(x-10, y-2, 8, 0xCE79);
        tft->fillCircle(x+10, y-2, 8, 0xCE79);
        tft->drawLine(x-8, y+8, x-8, y+14, WHITE);
        tft->drawLine(x-11, y+11, x-5, y+11, WHITE);
        tft->drawLine(x, y+8, x, y+14, WHITE);
        tft->drawLine(x-3, y+11, x+3, y+11, WHITE);
        tft->drawLine(x+8, y+8, x+8, y+14, WHITE);
        tft->drawLine(x+5, y+11, x+11, y+11, WHITE);
    }
    else if (cond.indexOf("fog") >= 0 || cond.indexOf("mist") >= 0 || cond.indexOf("haze") >= 0) {
        tft->drawLine(x-15, y-5, x+15, y-5, 0xBDF7);
        tft->drawLine(x-12, y, x+12, y, 0xBDF7);
        tft->drawLine(x-15, y+5, x+15, y+5, 0xBDF7);
        tft->drawLine(x-12, y+10, x+12, y+10, 0xBDF7);
    }
    else {
        tft->fillCircle(x-5, y-5, 10, YELLOW);
        tft->fillCircle(x+8, y+3, 8, 0x7BEF);
    }
}

void MyRobot61B::updateWeather() {
    if (WiFi.status() != WL_CONNECTED) return;

    HTTPClient http;
    String url =
        "http://api.openweathermap.org/data/2.5/weather?q=" + String(city) +
        "&units=metric&appid=" + apiKey + "&lang=en";

    http.begin(url);
    if (http.GET() == 200) {
        DynamicJsonDocument doc(1024);
        deserializeJson(doc, http.getString());
        
        lastTemp = String((float)doc["main"]["temp"], 1) + " C";
        
        if (doc["weather"].size() > 0) {
            weatherCondition = doc["weather"][0]["main"].as<String>();
            Serial.println("Weather condition: " + weatherCondition);
        }
    }
    http.end();
}

void MyRobot61B::updateTimeOnly() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) return;

    char buf[12];
    sprintf(buf, "%02d:%02d:%02d",
            timeinfo.tm_hour,
            timeinfo.tm_min,
            timeinfo.tm_sec);

    String currentTime(buf);

    if (currentTime != lastTimeString) {
        tft->fillRect(TIME_VALUE_X, TIME_Y, TIME_W, TIME_H, WHITE);
        tft->setTextColor(BROWN, WHITE);
        tft->setTextSize(2);
        tft->setCursor(TIME_VALUE_X, TIME_Y);
        tft->print(" ");
        tft->print(currentTime);
        lastTimeString = currentTime;
    }
}

void MyRobot61B::splitLinesSmart(const String& txt, String lines[], int& nLines, int maxWidth) {
    nLines = 0;
    String word = "", line = "";
    tft->setTextSize(2);
    
    for (size_t i = 0; i <= txt.length(); ++i) {
        char c = (i < txt.length()) ? txt[i] : ' ';
        
        if (c == ' ' || c == '\n' || i == txt.length()) {
            if (word.length() > 0) {
                String candidate = line;
                if (!candidate.isEmpty()) candidate += " ";
                candidate += word;
                
                int16_t x1, y1;
                uint16_t w, h;
                tft->getTextBounds(candidate.c_str(), 0, 0, &x1, &y1, &w, &h);
                
                if (w > maxWidth) {
                    if (!line.isEmpty()) {
                        lines[nLines++] = line;
                        if (nLines >= 30) return;
                    }
                    line = word;
                } else {
                    line = candidate;
                }
                word = "";
            }
            
            if (c == '\n') {
                if (!line.isEmpty()) {
                    lines[nLines++] = line;
                    if (nLines >= 30) return;
                    line = "";
                }
            }
        } else {
            word += c;
        }
    }

    if (!line.isEmpty() && nLines < 30) {
        lines[nLines++] = line;
    }
}

void MyRobot61B::drawDashboard() {
    // רקע לבן למעלה (מידע)
    tft->fillRect(0, 0, 480, 170, WHITE);
    
    // רקע בז' למטה (תזכורות)
    tft->fillRect(0, 170, 480, 150, BEIGE);

    struct tm timeinfo;
    getLocalTime(&timeinfo);

    String greeting;
    if (timeinfo.tm_hour >= 5 && timeinfo.tm_hour < 12) greeting = "Good Morning, Ben!";
    else if (timeinfo.tm_hour >= 12 && timeinfo.tm_hour < 19) greeting = "Good Afternoon, Ben!";
    else greeting = "Good Evening, Ben!";

    // כותרת בבז' ממורכזת
    tft->setTextSize(4);
    int16_t x1, y1;
    uint16_t w, h;
    tft->getTextBounds(greeting.c_str(), 0, 0, &x1, &y1, &w, &h);
    int centerX = (480 - w) / 2;
    
    tft->setTextColor(BEIGE, WHITE);
    tft->setCursor(centerX, 10);
    tft->println(greeting);

    // תאריך בחום
    tft->setTextColor(BROWN, WHITE);
    tft->setTextSize(2);
    tft->setCursor(15, 65);
    tft->print("Date: ");
    tft->printf("%02d/%02d/%d",
        timeinfo.tm_mday,
        timeinfo.tm_mon + 1,
        1900 + timeinfo.tm_year);

    // שעה בחום
    tft->setCursor(15, 95);
    tft->print("Time: ");
    
    char timeStr[20];
    sprintf(timeStr, "%02d:%02d:%02d",
        timeinfo.tm_hour,
        timeinfo.tm_min,
        timeinfo.tm_sec);
    lastTimeString = String(timeStr);
    tft->print(lastTimeString);

    // טמפרטורה
    tft->setTextColor(BROWN, WHITE);
    tft->setCursor(15, 130);
    tft->print("Temp in Jerusalem: ");
    
    // צבע טמפרטורה לפי ערך
    float temp = lastTemp.substring(0, lastTemp.indexOf(" ")).toFloat();
    uint16_t tempColor;
    if (temp < 10) tempColor = SKY_BLUE;
    else if (temp < 20) tempColor = LIME;
    else if (temp < 30) tempColor = ORANGE;
    else tempColor = RED;
    
    tft->setTextColor(tempColor, WHITE);
    tft->print(lastTemp);
    
    // צייר אייקון מזג אויר בצד ימין
    drawWeatherIcon(430, 140, weatherCondition);

    // תזכורות על רקע בז'
    tft->setTextSize(3);
    tft->setTextColor(WHITE, BEIGE);
    tft->setCursor(15, 180);
    tft->println("Reminders:");
    
    tft->setTextSize(2);
    tft->setTextColor(WHITE, BEIGE);
    int y = 220;
    
    for (int i = 0; i < reminderCount && i < 4; i++) {
        if (reminders[i].text.length() > 0) {
            tft->setCursor(15, y);
            tft->print(String(i + 1) + ". ");
            
            String displayText = reminders[i].text;
            if (displayText.length() > 35) {
                displayText = displayText.substring(0, 32) + "...";
            }
            tft->println(displayText);
            y += 24;
        }
    }
}

void MyRobot61B::dismissPopup() {
    popupActive = false;
    
    if (activeReminderIndex >= 0 && activeReminderIndex < reminderCount) {
        for (int i = activeReminderIndex; i < reminderCount - 1; i++) {
            reminders[i] = reminders[i + 1];
        }
        reminderCount--;
        activeReminderIndex = -1;
    }

    tft->fillScreen(BLACK);
    drawDashboard();
}

long MyRobot61B::reminderToTimestamp(const Reminder& r) {
    if (!r.active) return LONG_MAX;
    
    struct tm t = {0};
    t.tm_year = r.year - 1900;
    t.tm_mon = r.month - 1;
    t.tm_mday = r.day;
    t.tm_hour = r.hour;
    t.tm_min = r.minute;
    t.tm_sec = 0;
    
    return mktime(&t);
}

int MyRobot61B::compareReminders(const void* a, const void* b) {
    Reminder* r1 = (Reminder*)a;
    Reminder* r2 = (Reminder*)b;
    
    if (!r1->active && !r2->active) return 0;
    if (!r1->active) return 1;
    if (!r2->active) return -1;
    
    if (r1->year != r2->year) return r1->year - r2->year;
    if (r1->month != r2->month) return r1->month - r2->month;
    if (r1->day != r2->day) return r1->day - r2->day;
    if (r1->hour != r2->hour) return r1->hour - r2->hour;
    return r1->minute - r2->minute;
}

void MyRobot61B::sortRemindersByDate() {
    if (reminderCount <= 1) return;
    
    qsort(reminders, reminderCount, sizeof(Reminder), compareReminders);
    
    Serial.println("📅 Reminders sorted by date:");
    for (int i = 0; i < reminderCount; i++) {
        if (reminders[i].active) {
            Serial.printf("  %d. %02d/%02d/%d %02d:%02d - %s\n", 
                         i+1, reminders[i].day, reminders[i].month, reminders[i].year,
                         reminders[i].hour, reminders[i].minute, reminders[i].text.c_str());
        }
    }
}