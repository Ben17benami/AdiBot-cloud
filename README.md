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

ADIBOT is the cloud side of a talking robot. A user types a question into a mobile-friendly web app; the question is
delivered over **MQTT** to the robot, the robot answers, and the answer shows up in the app's conversation history.

- 📱 **Works on any device**: installable as a PWA (add to home screen on iOS / Android)
- ⚡ **Serverless**: two small Vercel functions, no server to keep running
- 🔁 **Two-way messaging** through a cloud MQTT broker (CloudAMQP)
- 💬 **Conversation history** with "waiting for robot" status and expandable long answers

## How it works

```
 ┌──────────────┐  POST /api/ask   ┌─────────────────┐  robot/question  ┌──────────────┐
 │  Web app     │ ───────────────▶ │ Vercel function │ ───────────────▶ │              │
 │  (browser /  │                  └─────────────────┘                  │  MQTT broker │ ◀──▶  🤖 Robot
 │   phone)     │  GET /api/answer ┌─────────────────┐   robot/answer   │ (CloudAMQP)  │
 │              │ ◀─────────────── │ Vercel function │ ◀─────────────── │              │
 └──────────────┘    (polling)     └─────────────────┘                  └──────────────┘
```

1. The app sends the question to `/api/ask`, which publishes it to the MQTT topic **`robot/question`**.
2. The robot listens on that topic, generates an answer and publishes it to **`robot/answer`** as a retained message:
   ```json
   { "question": "...", "answer": "...", "ts": 12345 }
   ```
3. The app polls `/api/answer` once a second. A new `ts` value means a fresh answer, which is added to the history.

## Project structure

| Path | Purpose |
|---|---|
| `index.html`, `styles.css`, `client.js` | The web app (UI, history, polling) |
| `manifest.json`, `adibot-icon.png` | PWA manifest and icon |
| `api/ask.js` | Serverless function: publishes a question to `robot/question` |
| `api/answer.js` | Serverless function: reads the latest message from `robot/answer` |

## Tech stack

HTML · CSS · JavaScript · Node.js · [Vercel Serverless Functions](https://vercel.com/docs/functions) · MQTT ([mqtt.js](https://github.com/mqttjs/MQTT.js)) · [CloudAMQP](https://www.cloudamqp.com/)

## Running it yourself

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
