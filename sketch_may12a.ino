#define BLYNK_TEMPLATE_ID "TMPL6IfUqpAoo"
#define BLYNK_TEMPLATE_NAME "phathienchuyendong"
#define BLYNK_AUTH_TOKEN "UcTJb6htQOFKtHrH9f1lhNDPjl_owP-A"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// ===================================================
// WIFI
// ===================================================
char ssid[] = "HuyHoang";
char pass[] = "huyhoang";

// ===================================================
// PIN
// ===================================================
const int pirPin = 23;
const int buzzerPin = 18;

// ===================================================
// SYSTEM
// ===================================================
bool systemArmed = true;

// ===================================================
// TIMER
// ===================================================
BlynkTimer timer;

// ===================================================
// PUSH DELAY
// thời gian giữa 2 notification
// ===================================================
unsigned long lastAlert = 0;
const unsigned long ALERT_DELAY = 10000;

// ===================================================
// TRIGGER BLOCK
// thời gian khóa chống spam
// ===================================================
unsigned long lastTriggerTime = 0;
const unsigned long TRIGGER_BLOCK_TIME = 5000;

// ===================================================
// PIR FILTER
// PIR phải HIGH liên tục 100ms
// ===================================================
unsigned long motionStartTime = 0;
const unsigned long PIR_CONFIRM_TIME = 100;

// ===================================================
// APP LED TIMER
// ===================================================
unsigned long ledOnTime = 0;
bool ledState = false;

const unsigned long LED_ON_TIME = 1000;

// ===================================================
// BLYNK SWITCH
// ===================================================
BLYNK_WRITE(V0)
{
    int value = param.asInt();

    if (value == 1)
    {
        systemArmed = true;

        Serial.println("SYSTEM ON");

        Blynk.virtualWrite(V2,
                           "SYSTEM ON");
    }
    else
    {
        systemArmed = false;

        noTone(buzzerPin);

        Blynk.virtualWrite(V1, 0);

        Blynk.virtualWrite(V2,
                           "SYSTEM OFF");

        Serial.println("SYSTEM OFF");
    }
}

// ===================================================
// BEEP
// ===================================================
void beepInstant()
{
    tone(buzzerPin,
         3000,
         80);
}

// ===================================================
// CHECK PIR
// ===================================================
void checkPIR()
{
    int val = digitalRead(pirPin);

    // ===================================================
    // PIR HIGH
    // ===================================================
    if (val == HIGH &&
        systemArmed)
    {
        // bắt đầu tính thời gian HIGH
        if (motionStartTime == 0)
        {
            motionStartTime = millis();
        }

        // HIGH đủ lâu => xác nhận chuyển động
        if (millis() - motionStartTime >=
            PIR_CONFIRM_TIME)
        {
            // chống spam trigger
            if (millis() - lastTriggerTime >=
                TRIGGER_BLOCK_TIME)
            {
                lastTriggerTime = millis();

                Serial.println("MOTION DETECTED");

                // ===================================================
                // BEEP
                // ===================================================
                beepInstant();

                // ===================================================
                // APP LED
                // ===================================================
                Blynk.virtualWrite(V1, 255);

                ledState = true;
                ledOnTime = millis();

                // ===================================================
                // STATUS
                // ===================================================
                Blynk.virtualWrite(V2,
                                   "MOTION DETECTED");

                // ===================================================
                // PUSH
                // ===================================================
                if (millis() - lastAlert >=
                    ALERT_DELAY)
                {
                    Serial.println("SEND PUSH");

                    Blynk.logEvent(
                        "motion_alert",
                        "PHAT HIEN CHUYEN DONG");

                    lastAlert = millis();
                }
            }
        }
    }

    // ===================================================
    // PIR LOW
    // ===================================================
    else
    {
        // reset bộ đếm HIGH
        motionStartTime = 0;
    }

    // ===================================================
    // AUTO OFF LED APP
    // ===================================================
    if (ledState &&
        millis() - ledOnTime >=
            LED_ON_TIME)
    {
        Blynk.virtualWrite(V1, 0);

        ledState = false;

        if (systemArmed)
        {
            Blynk.virtualWrite(
                V2,
                "SYSTEM ACTIVE");
        }
    }
}

// ===================================================
// SETUP
// ===================================================
void setup()
{
    Serial.begin(115200);

    delay(1000);

    Serial.println("BOOTING...");

    // ===================================================
    // WIFI STABLE
    // ===================================================
    WiFi.mode(WIFI_STA);

    WiFi.setSleep(false);

    // ===================================================
    // PIN
    // ===================================================
    pinMode(pirPin, INPUT);

    pinMode(buzzerPin,
            OUTPUT);

    digitalWrite(buzzerPin,
                 LOW);

    // ===================================================
    // PIR WARMUP
    // ===================================================
    Serial.println("PIR warming up...");

    delay(20000);

    // ===================================================
    // WIFI CONNECT
    // ===================================================
    WiFi.begin(ssid,
               pass);

    Serial.print("Connecting WiFi");

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);

        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi Connected");

    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // ===================================================
    // BLYNK CONNECT
    // ===================================================
    Blynk.config(BLYNK_AUTH_TOKEN);

    if (Blynk.connect())
    {
        Serial.println("Blynk Connected");
    }
    else
    {
        Serial.println("Blynk Failed");
    }

    // ===================================================
    // APP INIT
    // ===================================================
    Blynk.virtualWrite(V0, 1);

    Blynk.virtualWrite(V1, 0);

    Blynk.virtualWrite(V2,
                       "SYSTEM ACTIVE");

    // ===================================================
    // TIMER
    // ===================================================
    timer.setInterval(30L,
                      checkPIR);

    Serial.println("SYSTEM READY");
}

// ===================================================
// LOOP
// ===================================================
void loop()
{
    if (!Blynk.connected())
    {
        Blynk.connect();
    }

    Blynk.run();

    timer.run();
}