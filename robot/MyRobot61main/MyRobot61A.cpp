/*
 * MyRobot61A.cpp
 * מימוש מחלקה למסך A
 */

#include "MyRobot61A.h"
#include "MyRobot61B.h"

MyRobot61A* MyRobot61A::_instance = nullptr;

/* ==================== CONSTRUCTOR ==================== */
MyRobot61A::MyRobot61A(TFT_eSPI *display) 
  : tft(display), mqttClient(espClient) {
  MyRobot61A::_instance = this;
  totalLines = 0;
  totalQuestionLines = 0;
  currentPage = 0;
  linesPerPage = 0;
  totalPages = 1;
}

/* ==================== STATIC MQTT CALLBACK ==================== */
void MyRobot61A::mqtt_static_callback(char* topic, byte* payload, unsigned int length) {
  if (MyRobot61A::_instance) {
    MyRobot61A::_instance->mqttCallback(topic, payload, length);
  }
}

/* ==================== INIT ==================== */
void MyRobot61A::init() {
  Serial.println("--- STARTING ROBOT (A) ---");

  tft->init();
  tft->setRotation(1);
  tft->fillScreen(TFT_BLACK);
  tft->setTextSize(2);
  tft->setTextColor(TFT_WHITE, TFT_BLACK);
  tft->drawString("Connecting WiFi...", LEFT_MARGIN, 10);

  WiFi.begin(ssid, password);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
    delay(200);
  }

  if (WiFi.status() != WL_CONNECTED) {
    tft->fillScreen(TFT_RED);
    tft->drawString("WiFi FAILED!", LEFT_MARGIN, 40);
    Serial.println("WiFi FAILED");
  } else {
    tft->fillScreen(TFT_BLACK);
    tft->drawString("WiFi Connected!", LEFT_MARGIN, 10);
    tft->setTextColor(TFT_YELLOW, TFT_BLACK);
    const char* message = "ADIBOT at your service";
    int startY = 80;
    int startX = (tft->width() - tft->textWidth(message)) / 2;
    tft->drawString(message, startX, startY);
    Serial.println("WiFi Connected");
  }

  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setKeepAlive(120);  // ✅ 120 שניות במקום 15
  mqttClient.setSocketTimeout(120);  // ✅ timeout ארוך
  mqttClient.setCallback(MyRobot61A::mqtt_static_callback);
}

/* ==================== LOOP ==================== */
void MyRobot61A::loop() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(500);
    return;
  }
  if (!mqttClient.connected()) {
    connectMQTT();
  }
  mqttClient.loop();
  handleTouch();
}

/* ==================== IS REMINDER QUESTION ==================== */
// בודק האם השאלה היא בקשת תזכורת לפי מילות מפתח
bool MyRobot61A::isReminderQuestion(const String& question) {
  String lower = question;
  lower.toLowerCase();
  if (lower.indexOf("remind") >= 0) return true;
  if (lower.indexOf("reminder") >= 0) return true;
  if (lower.indexOf("set a") >= 0 && lower.indexOf("alarm") >= 0) return true;
  if (lower.indexOf("set a") >= 0 && lower.indexOf("alert") >= 0) return true;
  if (lower.indexOf("don't forget") >= 0) return true;
  if (lower.indexOf("dont forget") >= 0) return true;
  if (lower.indexOf("schedule") >= 0 && lower.indexOf(" at ") >= 0) return true;
  return false;
}

/* ==================== CLEAN TEXT ==================== */
String MyRobot61A::cleanText(String text) {
  text.replace("<s>", "");
  text.replace("</s>", "");
  text.replace("<|begin|>", "");
  text.replace("<|end|>", "");
  text.replace("/s", "");
  text.replace("\\n", "\n");
  text.replace("[OUT]", "");
  text.replace("[/OUT]", "");
  text.replace("[out]", "");
  text.replace("[/out]", "");
  while (text.indexOf('[') != -1) text.replace("[", "");
  while (text.indexOf(']') != -1) text.replace("]", "");
  String out = "";
  for (int i = 0; i < (int)text.length(); i++) {
    unsigned char c = text[i];
    if (c >= 32 && c <= 126) { out += (char)c; continue; }
    if (c >= 0x80) { out += (char)c; continue; }
  }
  while (out.indexOf("  ") != -1) out.replace("  ", " ");
  out.trim();
  return out;
}

/* ==================== CLEAN REMINDER TEXT ==================== */
String MyRobot61A::cleanReminderText(String text) {
  text.trim();
  while (text.length() > 0 && (text[0] == '\'' || text[0] == '"' ||
         text[0] == '{' || text[0] == '[' || text[0] == '}' ||
         text[0] == ']' || text[0] == '`')) {
    text.remove(0, 1);
  }
  while (text.length() > 0) {
    char last = text[text.length() - 1];
    if (last == '\'' || last == '"' || last == '{' || last == '[' ||
        last == '}' || last == ']' || last == '`') {
      text.remove(text.length() - 1);
    } else {
      break;
    }
  }
  // חתוך בשורה הראשונה בלבד
  int nlPos = text.indexOf('\n');
  if (nlPos > 0) text = text.substring(0, nlPos);
  text.trim();
  return text;
}

/* ==================== SPLIT LINES SMART ==================== */
void MyRobot61A::splitLinesSmart(const String& txt, String lines[], int& nLines, int maxWidth) {
  nLines = 0;
  String word = "", line = "";
  tft->setTextSize(2);
  const int yieldEvery = 200;
  int counter = 0;
  for (size_t i = 0; i <= txt.length(); ++i) {
    char c = (i < txt.length()) ? txt[i] : ' ';
    counter++;
    if (c == ' ' || c == '\n' || i == txt.length()) {
      if (word.length() > 0) {
        String candidate = line;
        if (!candidate.isEmpty()) candidate += " ";
        candidate += word;
        int w = tft->textWidth(candidate);
        if (w > maxWidth) {
          if (!line.isEmpty()) lines[nLines++] = line;
          int wWord = tft->textWidth(word);
          if (wWord > maxWidth) {
            String tmp = "";
            for (int k = 0; k < (int)word.length(); k++) {
              tmp += word[k];
              if (tft->textWidth(tmp) > maxWidth) {
                tmp.remove(tmp.length() - 1);
                lines[nLines++] = tmp;
                tmp = "";
                tmp += word[k];
              }
            }
            line = tmp;
          } else {
            line = word;
          }
        } else {
          if (line.isEmpty()) line = word;
          else line += " " + word;
        }
        word = "";
      }
      if (c == '\n') {
        if (!line.isEmpty()) {
          lines[nLines++] = line;
          line = "";
        }
      }
    } else {
      word += c;
    }
    if (counter >= yieldEvery) {
      yield();
      counter = 0;
    }
  }
  if (!line.isEmpty()) lines[nLines++] = line;
}

/* ==================== DRAW SCROLL UI ==================== */
void MyRobot61A::drawScrollUI() {
  int barX = SCREEN_WIDTH - SCROLLBAR_WIDTH - 13;
  int top  = BUTTON_SIZE + 10;
  int bot  = SCREEN_HEIGHT - BUTTON_SIZE - 10;
  int h    = bot - top;

  tft->fillRect(barX, top, SCROLLBAR_WIDTH, h, TFT_DARKGREY);

  float ratio = (float)currentPage / max(1, totalPages - 1);
  int indH = max(12, h / max(1, totalPages));
  int indY = top + (h - indH) * ratio;

  tft->fillRect(barX, indY, SCROLLBAR_WIDTH, indH, TFT_YELLOW);
  tft->fillTriangle(SCREEN_WIDTH - BUTTON_SIZE / 2, 8, SCREEN_WIDTH - BUTTON_SIZE + 8, BUTTON_SIZE - 8, SCREEN_WIDTH - 8, BUTTON_SIZE - 8, TFT_YELLOW);
  tft->fillTriangle(SCREEN_WIDTH - BUTTON_SIZE / 2, SCREEN_HEIGHT - 8, SCREEN_WIDTH - BUTTON_SIZE + 8, SCREEN_HEIGHT - BUTTON_SIZE + 8, SCREEN_WIDTH - 8, SCREEN_HEIGHT - BUTTON_SIZE + 8, TFT_YELLOW);
}

/* ==================== SHOW PAGE ==================== */
void MyRobot61A::showPage() {
  tft->fillScreen(TFT_BLACK);

  int barX = SCREEN_WIDTH - SCROLLBAR_WIDTH - 13;
  int maxWidth = barX - LEFT_MARGIN - 5;

  tft->setTextSize(2);

  int y = 10;
  tft->setTextColor(QUESTION_COLOR, TFT_BLACK);
  for (int i = 0; i < totalQuestionLines; i++) {
    tft->drawString(questionLines[i], LEFT_MARGIN, y);
    y += LINE_HEIGHT;
  }

  tft->setTextColor(TFT_WHITE, TFT_BLACK);
  int startIndex = currentPage * linesPerPage;
  int baseY = y + 10;

  for (int i = 0; i < linesPerPage; i++) {
    int idx = startIndex + i;
    if (idx < totalLines) {
      tft->drawString(replyLines[idx], LEFT_MARGIN, baseY + i * LINE_HEIGHT);
    }
  }

  tft->setTextSize(1);
  tft->setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  String pageInfo = "Page " + String(currentPage + 1) + "/" + String(totalPages);
  tft->drawCentreString(pageInfo, SCREEN_WIDTH / 2, SCREEN_HEIGHT - 15, 1);

  drawScrollUI();
}

/* ==================== SHOW ASKING ANIMATION ==================== */
void MyRobot61A::showAskingAnimation(const String &q) {
  tft->fillScreen(TFT_BLACK);

  String askLines[40];
  int askCount = 0;
  int maxWidth = SCREEN_WIDTH - LEFT_MARGIN - 10;
  splitLinesSmart("* " + q, askLines, askCount, maxWidth);

  int y = 10;
  tft->setTextSize(2);
  tft->setTextColor(QUESTION_COLOR, TFT_BLACK);
  for (int i = 0; i < askCount; i++) {
    tft->drawString(askLines[i], LEFT_MARGIN, y);
    y += LINE_HEIGHT;
  }

  tft->setTextSize(3);
  int cx = SCREEN_WIDTH / 2;
  int cy = SCREEN_HEIGHT / 2 - 10;
  for (int dots = 0; dots <= 3; dots++) {
    tft->fillRect(0, cy - 10, SCREEN_WIDTH, 60, TFT_BLACK);
    String txt = "Asking AI";
    for (int d = 0; d < dots; d++) txt += ".";
    tft->drawCentreString(txt, cx, cy, 2);
    delay(350);
  }
}

/* ==================== HELPER: Check if leap year ==================== */
bool MyRobot61A::isLeapYear(int year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/* ==================== HELPER: Get days in month ==================== */
int MyRobot61A::getDaysInMonth(int month, int year) {
  if (month == 2) return isLeapYear(year) ? 29 : 28;
  if (month == 4 || month == 6 || month == 9 || month == 11) return 30;
  return 31;
}

/* ==================== ASK AI AND SHOW ==================== */
void MyRobot61A::askAIAndShow(String displayQuestion, String fullQuestion) {
  questionText = displayQuestion;
  fullQuestion = convertRelativeDates(fullQuestion);
  Serial.println("Converted question: " + fullQuestion);
  showAskingAnimation(displayQuestion);

  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(apiURL);
  http.setTimeout(30000);  // ✅ 30 שניות timeout
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + String(apiKey));
  http.addHeader("HTTP-Referer", refHdr);
  http.addHeader("X-Title", titleHdr);

  // ✅ escape תווים מיוחדים כדי לא לשבור את ה-JSON
  String safeQuestion = fullQuestion;
  safeQuestion.replace("\\", "\\\\");
  safeQuestion.replace("\"", "\\\"");
  safeQuestion.replace("\n", "\\n");
  safeQuestion.replace("\r", "");

  // ✅ בנה messages עם היסטוריית שיחה
  String messagesJson = "[";
  for (int i = 0; i < historyCount; i++) {
    if (i > 0) messagesJson += ",";
    String safeContent = history[i].content;
    safeContent.replace("\\", "\\\\");
    safeContent.replace("\"", "\\\"");
    safeContent.replace("\n", "\\n");
    messagesJson += "{\"role\":\"" + history[i].role + "\",\"content\":\"" + safeContent + "\"}";
  }
  if (historyCount > 0) messagesJson += ",";
  messagesJson += "{\"role\":\"user\",\"content\":\"" + safeQuestion + "\"}";
  messagesJson += "]";

  String payload = "{\"model\":\"" + String(model) + "\",\"messages\":" + messagesJson + "}";

  int code = http.POST(payload);

  if (code != 200) {
    http.end();
    Serial.println("HTTP Error: " + String(code));
    tft->fillScreen(TFT_BLACK);
    tft->setTextColor(TFT_RED, TFT_BLACK);
    tft->setTextSize(2);
    tft->drawString("API Error: " + String(code), LEFT_MARGIN, 100);
    return;
  }

  String response = http.getString();
  http.end();

  DynamicJsonDocument doc(32768);
  DeserializationError err = deserializeJson(doc, response);
  String rawReply;

  if (!err) {
    JsonArray choices = doc["choices"];
    if (!choices.isNull() && choices.size() > 0)
      rawReply = choices[0]["message"]["content"].as<String>();
  } else {
    int pos = response.indexOf("\"content\":");
    if (pos >= 0) {
      pos = response.indexOf("\"", pos + 10);
      int end = response.indexOf("\"", pos + 1);
      if (pos > 0 && end > pos)
        rawReply = response.substring(pos + 1, end);
    }
    if (rawReply.length() == 0) rawReply = response;
  }

  String reply = cleanText(rawReply);

  Serial.println("========== AI REPLY ==========");
  Serial.println(reply);
  Serial.println("==============================");

  // ✅ נסה לפרסר תזכורת רק אם השאלה היא בקשת תזכורת
  bool parsedAsReminder = false;
  bool isDateInvalid = false;
  bool foundReminder = false;

  String dateS = "", timeS = "", textS = "";

  if (isReminderQuestion(displayQuestion)) {

    // ניסיון JSON
    DynamicJsonDocument jdoc(2048);
    if (deserializeJson(jdoc, reply) == DeserializationError::Ok) {
      if (jdoc.containsKey("date") && jdoc.containsKey("time") && jdoc.containsKey("text")) {
        dateS = jdoc["date"].as<String>();
        timeS = jdoc["time"].as<String>();
        textS = jdoc["text"].as<String>();
        foundReminder = true;
        Serial.println("Found JSON reminder");
      }
    }

    // ✅ ניסיון פורמט ידני - רק עם separators מדויקים
    if (!foundReminder) {
      bool hasDateField = reply.indexOf("date:") >= 0 || reply.indexOf("date :") >= 0;
      bool hasTimeField = reply.indexOf("time:") >= 0 || reply.indexOf("time :") >= 0;
      bool hasTextField = reply.indexOf("text:") >= 0 || reply.indexOf("text :") >= 0;
      bool hasSeparator = reply.indexOf(" - ") >= 0;

      if (hasDateField && hasTimeField && hasTextField && hasSeparator) {
        int dateIdx = reply.indexOf("date");
        int timeIdx = reply.indexOf("time");
        int textIdx = reply.indexOf("text");

        // Parse date
        int dateStart = reply.indexOf(":", dateIdx) + 1;
        while (dateStart < (int)reply.length() && (reply[dateStart] == ' ' || reply[dateStart] == '"'))
          dateStart++;
        int dateEnd = reply.indexOf(" ", dateStart);
        if (dateEnd < 0) dateEnd = reply.length();
        dateS = reply.substring(dateStart, dateEnd);
        dateS.trim();
        dateS.replace("\"", "");

        // Parse time
        int timeStart = reply.indexOf(":", timeIdx) + 1;
        while (timeStart < (int)reply.length() && (reply[timeStart] == ' ' || reply[timeStart] == '"'))
          timeStart++;
        int timeEnd = reply.indexOf(" ", timeStart);
        if (timeEnd < 0) timeEnd = reply.length();
        timeS = reply.substring(timeStart, timeEnd);
        timeS.trim();
        timeS.replace("\"", "");

        // Parse text
        int textStart = reply.indexOf(":", textIdx) + 1;
        while (textStart < (int)reply.length() && (reply[textStart] == ' ' || reply[textStart] == '"'))
          textStart++;
        textS = reply.substring(textStart);
        textS.trim();
        textS.replace("\"", "");

        if (dateS.length() > 0 && timeS.length() > 0 && textS.length() > 0) {
          foundReminder = true;
          Serial.println("Found manual format reminder");
        }
      }
    }
  }

  if (foundReminder) {
    Serial.println("Parsing: date=\"" + dateS + "\" time=\"" + timeS + "\" text=\"" + textS + "\"");

    int Y = 0, M = 0, D = 0, hh = 0, mm = 0;

    // Decode date
    dateS.replace("/", ".");
    dateS.replace("-", ".");
    dateS.trim();
    int p1 = dateS.indexOf('.');
    int p2 = dateS.indexOf('.', p1 + 1);
    if (p1 > 0 && p2 > p1) {
      int v1 = dateS.substring(0, p1).toInt();
      int v2 = dateS.substring(p1 + 1, p2).toInt();
      int v3 = dateS.substring(p2 + 1).toInt();
      if (v1 >= 1000) { // YYYY.MM.DD
        Y = v1; M = v2; D = v3;
      } else { // DD.MM.YYYY or DD.MM.YY
        D = v1; M = v2;
        if (String(v3).length() == 2) Y = 2000 + v3;
        else Y = v3;
      }
    }

    // Decode time
    int tp = timeS.indexOf(':');
    if (tp > 0) {
      hh = timeS.substring(0, tp).toInt();
      mm = timeS.substring(tp + 1).toInt();
    }

    Serial.printf("Parsed: Y=%d M=%d D=%d hh=%d mm=%d\n", Y, M, D, hh, mm);

    // ✅ בדיקת אורך ספרות - לפני כל בדיקה אחרת
    {
      int dp1 = dateS.indexOf('.');
      int dp2 = dateS.indexOf('.', dp1 + 1);
      String rawP1 = (dp1 > 0) ? dateS.substring(0, dp1) : "";
      String rawP2 = (dp1 > 0 && dp2 > dp1) ? dateS.substring(dp1 + 1, dp2) : "";
      String rawP3 = (dp2 > 0) ? dateS.substring(dp2 + 1) : "";
      String rawDay, rawMonth, rawYear;
      if (rawP1.length() == 4 || rawP1.toInt() >= 1000) {
        rawYear = rawP1; rawMonth = rawP2; rawDay = rawP3;
      } else {
        rawDay = rawP1; rawMonth = rawP2; rawYear = rawP3;
      }
      String rawHour = (timeS.indexOf(':') > 0) ? timeS.substring(0, timeS.indexOf(':')) : timeS;
      String rawMin  = (timeS.indexOf(':') > 0) ? timeS.substring(timeS.indexOf(':') + 1) : "";

      if (rawDay.length() > 2 || rawMonth.length() > 2 || rawYear.length() > 4 ||
          rawHour.length() > 2 || rawMin.length() > 2) {
        String digitErrors = "Too many digits:\n";
        if (rawDay.length() > 2)   digitErrors += "Day: " + rawDay + " (max 2 digits)\n";
        if (rawMonth.length() > 2) digitErrors += "Month: " + rawMonth + " (max 2 digits)\n";
        if (rawYear.length() > 4)  digitErrors += "Year: " + rawYear + " (max 4 digits)\n";
        if (rawHour.length() > 2)  digitErrors += "Hour: " + rawHour + " (max 2 digits)\n";
        if (rawMin.length() > 2)   digitErrors += "Minute: " + rawMin + " (max 2 digits)\n";

        String reply = "Reminder Error:\n" + digitErrors + "\nReceived:\nDate: " + dateS + "\nTime: " + timeS;
        Serial.println("Invalid reminder (digits): " + digitErrors);

        int barX2 = SCREEN_WIDTH - SCROLLBAR_WIDTH - 13;
        int maxWidth2 = barX2 - LEFT_MARGIN - 5;
        splitLinesSmart(reply, replyLines, totalLines, maxWidth2);
        splitLinesSmart("* " + questionText, questionLines, totalQuestionLines, maxWidth2);
        int yTop2 = 10 + totalQuestionLines * LINE_HEIGHT + 10;
        int availHeight2 = SCREEN_HEIGHT - yTop2 - 30;
        if (availHeight2 < LINE_HEIGHT) availHeight2 = SCREEN_HEIGHT - TOP_MARGIN - 20;
        linesPerPage = max(1, availHeight2 / LINE_HEIGHT);
        totalPages = (totalLines + linesPerPage - 1) / linesPerPage;
        currentPage = 0;
        showPage();
        return;
      }
    }

    // ✅ Validate - כל בדיקה רצה רק אם הקודמת עברה
    bool isValid = true;
    String errors = "";

    if (Y == 0 || M == 0 || D == 0) {
      errors += "Cannot parse date format.\n";
      isValid = false;
    }

    if (isValid) {
      if (Y < 2024 || Y > 2100) {
        errors += "Invalid year: " + String(Y) + ".\n";
        isValid = false;
      }
    }

    if (isValid) {
      if (M < 1 || M > 12) {
        errors += "Invalid month: " + String(M) + ".\n";
        isValid = false;
      }
    }

    if (isValid) {
      int maxDays = getDaysInMonth(M, Y);
      if (D < 1 || D > maxDays) {
        errors += "Invalid day: " + String(D) + " (max " + String(maxDays) + " for this month).\n";
        isValid = false;
      }
    }

    if (isValid) {
      if (hh < 0 || hh > 23) {
        errors += "Invalid hour: " + String(hh) + ".\n";
        isValid = false;
      }
    }

    if (isValid) {
      if (mm < 0 || mm > 59) {
        errors += "Invalid minute: " + String(mm) + ".\n";
        isValid = false;
      }
    }

    // Check if date/time is in the past
    if (isValid) {
      struct tm timeinfo;
      if (getLocalTime(&timeinfo)) {
        bool isPast = false;
        if (Y < timeinfo.tm_year + 1900) isPast = true;
        else if (Y == timeinfo.tm_year + 1900) {
          if (M < timeinfo.tm_mon + 1) isPast = true;
          else if (M == timeinfo.tm_mon + 1) {
            if (D < timeinfo.tm_mday) isPast = true;
            else if (D == timeinfo.tm_mday) {
              if (hh < timeinfo.tm_hour || (hh == timeinfo.tm_hour && mm <= timeinfo.tm_min)) isPast = true;
            }
          }
        }
        if (isPast) {
          errors += "Date/time already passed.\n";
          isValid = false;
        }
      } else {
        errors += "Cannot validate date - RTC error.\n";
        isValid = false;
      }
    }


    // Add reminder or show error
    if (isValid) {
      if (pDisplayB) {
        String cleanedText = cleanReminderText(textS);
        pDisplayB->addReminder(Y, M, D, hh, mm, cleanedText);
        reply = "Reminder set for " + String(D) + "/" + String(M) + "/" + String(Y) +
                " at " + String(hh) + ":" + (mm < 10 ? "0" : "") + String(mm) + "\n" + cleanedText;
      }
      parsedAsReminder = true;
    } else {
      isDateInvalid = true;
      reply = "Reminder Error:\n" + errors + "\nReceived:\nDate: " + dateS + "\nTime: " + timeS;
      Serial.println("Invalid reminder: " + errors);
    }
  }

  // ✅ שמור להיסטוריה רק שאלות רגילות (לא תזכורות)
  if (!parsedAsReminder && !isDateInvalid) {
    // הוסף שאלה ותשובה להיסטוריה
    if (historyCount >= MAX_HISTORY - 1) {
      // הסר הכי ישן (shift)
      for (int i = 0; i < MAX_HISTORY - 2; i++)
        history[i] = history[i + 2];
      historyCount = MAX_HISTORY - 2;
    }
    history[historyCount++] = {"user", safeQuestion};
    history[historyCount++] = {"assistant", reply};
  }

    int barX = SCREEN_WIDTH - SCROLLBAR_WIDTH - 13;
  int maxWidth = barX - LEFT_MARGIN - 5;

  splitLinesSmart(reply, replyLines, totalLines, maxWidth);
  splitLinesSmart("* " + questionText, questionLines, totalQuestionLines, maxWidth);

  int yTop = 10 + totalQuestionLines * LINE_HEIGHT + 10;
  int availHeight = SCREEN_HEIGHT - yTop - 30;
  if (availHeight < LINE_HEIGHT) availHeight = SCREEN_HEIGHT - TOP_MARGIN - 20;

  linesPerPage = max(1, availHeight / LINE_HEIGHT);
  totalPages = (totalLines + linesPerPage - 1) / linesPerPage;
  currentPage = 0;

  showPage();

  // ✅ שלח תשובה חזרה לאפליקציה דרך MQTT (גם תזכורות וגם שגיאות)
  if (true) {
    // התחבר מחדש אם ניתקנו בזמן ה-HTTP request
    if (!mqttClient.connected()) {
      Serial.println("MQTT disconnected after HTTP - reconnecting for publish...");
      connectMQTT();
    }
    if (mqttClient.connected()) {
    String safeQ = displayQuestion;
    safeQ.replace("\\", "\\\\");
    safeQ.replace("\"", "\\\"");
    safeQ.replace("\n", " ");
    String safeR = reply;
    safeR.replace("\\", "\\\\");
    safeR.replace("\"", "\\\"");
    safeR.replace("\n", " ");
    String shortMsg = "{\"q\":\"" + safeQ + "\",\"a\":\"" + safeR + "\",\"ts\":" + String(millis()) + "}";
    bool pubResult = mqttClient.publish("robot/answer", shortMsg.c_str(), true);
    Serial.println(pubResult ? "Published OK!" : "Publish FAILED!");
    Serial.printf("MSG length: %d\n", shortMsg.length());
    }
  }
}

/* ==================== MQTT CALLBACK ==================== */
void MyRobot61A::mqttCallback(char* topic, byte* payload, unsigned int length) {
  String q = "";
  for (unsigned int i = 0; i < length; i++)
    q += (char)payload[i];

  Serial.println("MQTT QUESTION RECEIVED: " + q);



  String prompt;
  if (isReminderQuestion(q)) {
    // ✅ אם אין תאריך בשאלה - הוסף את תאריך היום
    String qWithDate = q;
    String lower = q;
    lower.toLowerCase();
    bool hasDate = (lower.indexOf("today") >= 0 || lower.indexOf("tomorrow") >= 0 ||
                    lower.indexOf("sunday") >= 0 || lower.indexOf("monday") >= 0 ||
                    lower.indexOf("tuesday") >= 0 || lower.indexOf("wednesday") >= 0 ||
                    lower.indexOf("thursday") >= 0 || lower.indexOf("friday") >= 0 ||
                    lower.indexOf("saturday") >= 0);
    // בדוק אם יש ספרות שנראות כמו תאריך (לפחות שתי ספרות עם . או /)
    if (!hasDate) {
      for (int i = 0; i < (int)q.length() - 2; i++) {
        if (isdigit(q[i]) && (q[i+1] == '.' || q[i+1] == '/') && isdigit(q[i+2])) {
          hasDate = true;
          break;
        }
      }
    }
    if (!hasDate) {
      struct tm timeinfo;
      if (getLocalTime(&timeinfo)) {
        String todayDate = String(timeinfo.tm_mday) + "." + String(timeinfo.tm_mon + 1) + "." + String(timeinfo.tm_year + 1900);
        qWithDate = q + " (today is " + todayDate + ", use this date if no date specified)";
        Serial.println("Added today date to reminder: " + todayDate);
      }
    }
    prompt = "Extract reminder details from this request. Respond ONLY in this exact format: date:DD.MM.YYYY - time:HH:MM - text:ACTION. IMPORTANT: Copy the date and time EXACTLY as the user wrote them, do NOT fix or change any values even if they seem wrong. If no date is mentioned, use today's date. The text field must contain ONLY the action word(s) (examples: clean, call mom, buy milk). No extra words, no punctuation. Request: " + qWithDate;
  } else {
    // ✅ שאלות רגילות - ענה בלי הוראות תזכורת
    prompt = q + " Answer shortly and clearly.";
  }

  askAIAndShow(q, prompt);
}

/* ==================== CONNECT MQTT ==================== */
void MyRobot61A::connectMQTT() {
  int attempt = 0;

  while (!mqttClient.connected()) {
    Serial.println("Connecting to MQTT...");
    if (mqttClient.connect("ESP32Client", mqtt_user, mqtt_pass)) {
      Serial.println("MQTT Connected!");
      if (mqttClient.subscribe(mqtt_topic_question))
        Serial.println("Subscribed to topic: " + String(mqtt_topic_question));
      else
        Serial.println("MQTT Subscribe failed!");
      break;
    } else {
      Serial.print("MQTT Connection failed, rc=");
      Serial.println(mqttClient.state());
      attempt++;
      delay(2000);
      if (attempt > 10) {
        WiFi.disconnect();
        WiFi.reconnect();
        attempt = 0;
      }
    }
  }
}

/* ==================== HANDLE TOUCH ==================== */
void MyRobot61A::handleTouch() {
  uint16_t tx = 0, ty = 0;
  bool pressed = tft->getTouch(&tx, &ty);

  if (pressed) {
    Serial.printf("TOUCH DETECTED: x=%d y=%d\n", tx, ty);
  }

  if (pressed) {
    if (tx > SCREEN_WIDTH - BUTTON_SIZE && ty > SCREEN_HEIGHT - BUTTON_SIZE) {
      if (currentPage > 0) {
        currentPage--;
        showPage();
        delay(200);
      }
    } else if (tx > SCREEN_WIDTH - BUTTON_SIZE && ty < BUTTON_SIZE) {
      if (currentPage < totalPages - 1) {
        currentPage++;
        showPage();
        delay(200);
      }
    }
  }
}

/* ==================== CONVERT RELATIVE DATES ==================== */
String MyRobot61A::convertRelativeDates(String question) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return question;

  int currentYear  = timeinfo.tm_year + 1900;
  int currentMonth = timeinfo.tm_mon + 1;
  int currentDay   = timeinfo.tm_mday;
  int currentWeekday = timeinfo.tm_wday;

  String lower = question;
  lower.toLowerCase();

  auto isWholeWord = [](const String& text, const String& word, int pos) -> bool {
    if (pos < 0) return false;
    if (pos > 0 && isalnum(text[pos - 1])) return false;
    int endPos = pos + word.length();
    if (endPos < (int)text.length() && isalnum(text[endPos])) return false;
    return true;
  };

  // TODAY
  int pos = lower.indexOf("today");
  if (pos >= 0 && isWholeWord(lower, "today", pos)) {
    String date = String(currentDay) + "." + String(currentMonth) + "." + String(currentYear);
    question.replace("today", date);
    question.replace("Today", date);
    return question;
  }

  // TOMORROW
  pos = lower.indexOf("tomorrow");
  if (pos >= 0 && isWholeWord(lower, "tomorrow", pos)) {
    int nextDay = currentDay + 1;
    int nextMonth = currentMonth;
    int nextYear = currentYear;
    int daysInMonth = getDaysInMonth(currentMonth, currentYear);
    if (nextDay > daysInMonth) {
      nextDay = 1;
      nextMonth++;
      if (nextMonth > 12) { nextMonth = 1; nextYear++; }
    }
    String date = String(nextDay) + "." + String(nextMonth) + "." + String(nextYear);
    question.replace("tomorrow", date);
    question.replace("Tomorrow", date);
    return question;
  }

  // ימי השבוע
  const char* englishDays[] = {"sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday"};
  for (int targetDay = 0; targetDay < 7; targetDay++) {
    pos = lower.indexOf(englishDays[targetDay]);
    if (pos >= 0 && isWholeWord(lower, englishDays[targetDay], pos)) {
      int daysUntil = targetDay - currentWeekday;
      if (daysUntil <= 0) daysUntil += 7;

      int nextDay = currentDay + daysUntil;
      int nextMonth = currentMonth;
      int nextYear = currentYear;

      while (nextDay > getDaysInMonth(nextMonth, nextYear)) {
        nextDay -= getDaysInMonth(nextMonth, nextYear);
        nextMonth++;
        if (nextMonth > 12) { nextMonth = 1; nextYear++; }
      }

      String date = String(nextDay) + "." + String(nextMonth) + "." + String(nextYear);
      String dayCapital = String(englishDays[targetDay]);
      dayCapital[0] = toupper(dayCapital[0]);
      question.replace(englishDays[targetDay], date);
      question.replace(dayCapital, date);
      return question;
    }
  }

  return question;
}