import mqtt from "mqtt";

export default async function handler(req, res) {
  if (req.method !== "POST") {
    return res.status(405).json({ ok: false, error: "Use POST only" });
  }

  const q = req.body?.question?.trim();
  if (!q) {
    return res.status(400).json({ ok: false, error: "Missing question" });
  }

  // MQTT credentials come from environment variables (set them in Vercel → Settings → Environment Variables)
  const MQTT_HOST = process.env.MQTT_HOST || "stingray.rmq.cloudamqp.com";
  const MQTT_PORT = Number(process.env.MQTT_PORT || 1883);
  const MQTT_USER = process.env.MQTT_USER;
  const MQTT_PASS = process.env.MQTT_PASS;

  if (!MQTT_USER || !MQTT_PASS) {
    return res.status(500).json({ ok: false, error: "Server is missing MQTT_USER / MQTT_PASS" });
  }

  const client = mqtt.connect(`mqtt://${MQTT_HOST}`, {
    port: MQTT_PORT,
    username: MQTT_USER,
    password: MQTT_PASS,
    reconnectPeriod: 0,
    connectTimeout: 8000,
  });

  const publishPromise = () =>
    new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        client.end(true);
        reject(new Error("MQTT connection timeout"));
      }, 8000);

      client.on("connect", () => {
        clearTimeout(timer);
        client.publish("robot/question", q, { qos: 0 }, (err) => {
          if (err) {
            reject(err);
          } else {
            resolve();
          }
        });
      });

      client.on("error", (err) => {
        clearTimeout(timer);
        reject(err);
      });
    });

  try {
    await publishPromise();
    client.end(true);
    return res.status(200).json({ ok: true, sent: q });
  } catch (err) {
    client.end(true);
    return res.status(500).json({ ok: false, error: err.message });
  }
}
