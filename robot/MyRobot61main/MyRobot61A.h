#ifndef MYROBOT61A_H
#define MYROBOT61A_H

#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#define MQTT_MAX_PACKET_SIZE 1024  // ✅ הגדל buffer
#include <PubSubClient.h>
#include "secrets.h"   // WiFi / API / MQTT credentials (not in Git - see secrets.example.h)

// Forward declaration
class MyRobot61B;

class MyRobot61A {
public:
  MyRobot61A(TFT_eSPI *display);
  void init();
  void loop();
  void setDisplayB(MyRobot61B* displayB) { pDisplayB = displayB; }

private:
  String cleanText(String text);
  String cleanReminderText(String text);
  String convertRelativeDates(String question);
  void splitLinesSmart(const String& txt, String lines[], int& nLines, int maxWidth);
  void drawScrollUI();
  void showPage();
  void showAskingAnimation(const String &q);
  void askAIAndShow(String displayQuestion, String fullQuestion);
  void mqttCallback(char* topic, byte* payload, unsigned int length);
  void connectMQTT();
  void handleTouch();
  bool isReminderQuestion(const String& question);

private:
  TFT_eSPI *tft;
  WiFiClient espClient;
  PubSubClient mqttClient;

  MyRobot61B* pDisplayB = nullptr;

  const char* ssid     = SECRET_WIFI_SSID;
  const char* password = SECRET_WIFI_PASSWORD;

  const char* apiKey   = SECRET_OPENROUTER_API_KEY;
  const char* apiURL   = "https://openrouter.ai/api/v1/chat/completions";
  const char* model    = "openrouter/auto";

  const char* refHdr   = "https://esp32.local";
  const char* titleHdr = "ESP32Robot";

  const char* mqtt_server = SECRET_MQTT_SERVER;
  const int   mqtt_port   = SECRET_MQTT_PORT;
  const char* mqtt_user   = SECRET_MQTT_USER;
  const char* mqtt_pass   = SECRET_MQTT_PASS;
  const char* mqtt_topic_question = "robot/question";

  static const int SCREEN_WIDTH  = 480;
  static const int SCREEN_HEIGHT = 320;
  static const int BUTTON_SIZE   = 36;
  static const int SCROLLBAR_WIDTH = 8;
  static const int LINE_HEIGHT   = 24;
  static const int LEFT_MARGIN   = 10;
  static const int TOP_MARGIN    = 80;
  static const int MAX_LINES     = 400;
  static const uint16_t QUESTION_COLOR = TFT_YELLOW;

  String questionText;
  String replyLines[MAX_LINES];
  String questionLines[MAX_LINES];

  int totalLines;
  int totalQuestionLines;
  int currentPage;
  int linesPerPage;
  int totalPages;

  // ✅ היסטוריית שיחה
  static const int MAX_HISTORY = 6; // 3 שאלות + 3 תשובות
  struct Message {
    String role;
    String content;
  };
  Message history[MAX_HISTORY];
  int historyCount = 0;

  bool parseAndValidateDate(
      const String& dateS,
      const String& timeS,
      int& Y, int& M, int& D,
      int& hh, int& mm,
      String& errorMsg
  );

  static MyRobot61A* _instance;
  static void mqtt_static_callback(char* topic, byte* payload, unsigned int length);
  bool isLeapYear(int year);
  int getDaysInMonth(int month, int year);
};

#endif