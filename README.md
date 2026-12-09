<p align="center">
  <img src="adibot-icon.png" alt="ADIBOT" width="120" />
</p>

<h1 align="center">ADIBOT</h1>

<p align="center">
  Ask a physical robot a question from any phone or browser, and get its answer back in real time.
  <br />
  <a href="https://adi-bot-cloud.vercel.app"><strong>Live demo →</strong></a>
</p>

---

## What it does

ADIBOT is a desk robot built on an **ESP32 with three screens**, plus a web app to talk to it.
A user types a question on their phone; it travels over **MQTT** to the robot, the robot asks an AI model, shows the
answer on its screen, and sends it back to the app.

- 🤖 **AI assistant on the robot**: answers questions through OpenRouter and keeps short conversation context
- ⏰ **Natural-language reminders**: "remind me tomorrow at 9 to call mom" is parsed into a date and time, validated, and shown as a pop-up when it is due
- 🌤️ **Dashboard screen**: greeting, live clock, weather and upcoming reminders
- 😊 **Animated face** on a round display that blinks at random intervals
- 📱 **Web app on any device**: installable as a PWA, with conversation history and a "waiting for robot" status
- ⚡ **Serverless backend**: two small Vercel functions and a cloud MQTT broker (CloudAMQP), no server to keep running

## How it works

```
 ┌──────────────┐  POST /api/ask   ┌─────────────────┐  robot/question  ┌──────────────┐
 │  Web app     │ ───────────────▶ │ Vercel function │ ───────────────▶ │              │      ┌──────────────┐
 │  (browser /  │                  └─────────────────┘                  │  MQTT broker │ ◀──▶ │  🤖 ESP32    │ ──▶ OpenRouter (AI)
 │   phone)     │  GET /api/answer ┌─────────────────┐   robot/answer   │ (CloudAMQP)  │      │  robot       │ ──▶ OpenWeather
 │              │ ◀─────────────── │ Vercel function │ ◀─────────────── │              │      └──────────────┘
 └──────────────┘    (polling)     └─────────────────┘                  └──────────────┘
```

1. The app sends the question to `/api/ask`, which publishes it to the MQTT topic **`robot/question`**.
2. The robot receives it, decides whether it is a normal question or a reminder request, and calls the AI model.
3. The robot shows the answer on its screen (or schedules the reminder) and publishes it to **`robot/answer`** as a retained message:
   ```json
   { "q": "...", "a": "...", "ts": 12345 }
   ```
4. The app polls `/api/answer` once a second. A new `ts` value means a fresh answer, which is added to the history.

## Project structure

| Path | Purpose |
|---|---|
| `index.html`, `styles.css`, `client.js` | The web app (UI, history, polling) |
| `manifest.json`, `adibot-icon.png` | PWA manifest and icon |
| `api/ask.js` | Serverless function: publishes a question to `robot/question` |
| `api/answer.js` | Serverless function: reads the latest message from `robot/answer` |
| `robot/MyRobot61main/` | ESP32 firmware (Arduino sketch) |
| ↳ `MyRobot61main.ino` | Entry point: WiFi, creates the three screens, main loop |
| ↳ `MyRobot61A.*` | Screen A: MQTT, AI requests, reminder parsing and date validation, scrolling answer view |
| ↳ `MyRobot61B.*` | Screen B: dashboard with clock (NTP), weather, sorted reminders and pop-up alerts |
| ↳ `MyRobot61C.*` | Screen C: animated blinking face |
| ↳ `secrets.example.h` | Template for WiFi, API and MQTT credentials |

## The robot

| Part | Details |
|---|---|
| Board | ESP32 Dev Module |
| Screen A (answers) | 480×320 TFT with touch, driven by TFT_eSPI (pins set in TFT_eSPI's `User_Setup.h`) |
| Screen B (dashboard) | ILI9488 480×320 on HSPI: CS 16, DC 17, RST 15, SCK 14, MOSI 13; XPT2046 touch CS 22 |
| Screen C (face) | GC9A01 240×240 round display, sharing VSPI with screen A: CS 25, DC 26, RST 27 (SCK 18, MOSI 23) |

**Arduino libraries:** TFT_eSPI · GFX Library for Arduino (Arduino_GFX) · XPT2046_Touchscreen · ArduinoJson · PubSubClient

**Flashing the firmware**

1. Install the [ESP32 board package](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html) and the libraries above in Arduino IDE.
2. In `robot/MyRobot61main/`, copy `secrets.example.h` to `secrets.h` and fill in your WiFi, OpenRouter, OpenWeather and MQTT details.
3. Open `MyRobot61main.ino`, select **ESP32 Dev Module** and upload.

## Tech stack

**Robot:** C++ · ESP32 · Arduino · MQTT (PubSubClient) · OpenRouter API · OpenWeather API · NTP

**Web:** HTML · CSS · JavaScript · Node.js · [Vercel Serverless Functions](https://vercel.com/docs/functions) · MQTT ([mqtt.js](https://github.com/mqttjs/MQTT.js)) · [CloudAMQP](https://www.cloudamqp.com/)

## Running the web app yourself

1. Create an MQTT broker (for example a free CloudAMQP instance) and note its host, username and password.
2. Fork this repository and import it into [Vercel](https://vercel.com/new).
3. In **Vercel → Project → Settings → Environment Variables**, add:

   | Name | Value |
   |---|---|
   | `MQTT_USER` | broker username |
   | `MQTT_PASS` | broker password |
   | `MQTT_HOST` | *(optional)* broker host, defaults to `stingray.rmq.cloudamqp.com` |
   | `MQTT_PORT` | *(optional)* defaults to `1883` |

4. Deploy, then point your robot at the same broker and topics.

For local development, copy `.env.example` to `.env`, fill it in, and run `npx vercel dev`.

## Author

**Ben Ben Ami** · [GitHub](https://github.com/Ben17benami)
