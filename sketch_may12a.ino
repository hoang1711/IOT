#define BLYNK_TEMPLATE_ID "TMPL6IfUqpAoo"
#define BLYNK_TEMPLATE_NAME "phathienchuyendong"
#define BLYNK_AUTH_TOKEN "UcTJb6htQOFKtHrH9f1lhNDPjl_owP-A"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include <BlynkSimpleEsp32.h>

// ===================================================
// WIFI
// ===================================================
char ssid[] = "HuyHoang";
char pass[] = "huyhoang";

// ===================================================
// TELEGRAM
// ===================================================
#define BOT_TOKEN "8500168372:AAGlcMJrOBlwEkwTrvMcLxraVq4kKzO5i54"
#define CHAT_ID "6979991261"

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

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
// ALERT DELAY
// ===================================================
unsigned long lastAlert = 0;
const unsigned long ALERT_DELAY = 10000;

// ===================================================
// PIR LOCK
// ===================================================
bool pirLocked = false;
unsigned long pirLockTime = 0;
const unsigned long TRIGGER_BLOCK_TIME = 5000;

// ===================================================
// APP LED TIMER
// ===================================================
unsigned long ledOnTime = 0;
bool ledState = false;
const unsigned long LED_ON_TIME = 1000;

// ===================================================
// SERIAL STATUS
// ===================================================
int lastPirState = -1;

// ===================================================
// TIME STAMP
// ===================================================
String getTimeStamp()
{
    unsigned long totalSeconds = millis() / 1000;

    unsigned long hours = totalSeconds / 3600;

    unsigned long minutes =
        (totalSeconds % 3600) / 60;

    unsigned long seconds =
        totalSeconds % 60;

    char buffer[20];

    sprintf(
        buffer,
        "[%02lu:%02lu:%02lu]",
        hours,
        minutes,
        seconds);

    return String(buffer);
}

// ===================================================
// BLYNK SWITCH
// ===================================================
BLYNK_WRITE(V0)
{
    int value = param.asInt();

    if (value == 1)
    {
        systemArmed = true;

        Serial.println(
            getTimeStamp() +
            " SYSTEM ON");

        Blynk.virtualWrite(
            V2,
            "SYSTEM ON");
    }
    else
    {
        systemArmed = false;

        digitalWrite(
            buzzerPin,
            LOW);

        Blynk.virtualWrite(V1, 0);

        Blynk.virtualWrite(
            V2,
            "SYSTEM OFF");

        Serial.println(
            getTimeStamp() +
            " SYSTEM OFF");
    }
}

// ===================================================
// BUZZER
// ===================================================
void beepInstant()
{
    digitalWrite(buzzerPin, HIGH);

    delay(50);

    digitalWrite(buzzerPin, LOW);
}

// ===================================================
// CHECK PIR
// ===================================================
void checkPIR()
{
    int val = digitalRead(pirPin);

    // ============================================
    // PIR LOCK
    // ============================================
    if (pirLocked)
    {
        if (millis() - pirLockTime >=
            TRIGGER_BLOCK_TIME)
        {
            pirLocked = false;

            Serial.println(
                getTimeStamp() +
                " PIR ACTIVE AGAIN");
        }
        else
        {
            return;
        }
    }

    // ============================================
    // SERIAL STATUS
    // ============================================
    if (val != lastPirState)
    {
        lastPirState = val;

        if (val == HIGH)
        {
            Serial.println(
                getTimeStamp() +
                " MOTION = 1");
        }
        else
        {
            Serial.println(
                getTimeStamp() +
                " NO MOTION = 0");
        }
    }

    // ============================================
    // LED APP OFF
    // ============================================
    if (ledState &&
        millis() - ledOnTime >= LED_ON_TIME)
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

    // ============================================
    // SYSTEM OFF
    // ============================================
    if (!systemArmed)
    {
        return;
    }

    // ============================================
    // MOTION DETECTED
    // ============================================
    if (val == HIGH)
    {
        Serial.println(
            getTimeStamp() +
            " MOTION DETECTED");

        // LOCK PIR 5s
        pirLocked = true;

        pirLockTime = millis();

        // BUZZER
        beepInstant();

        // APP LED
        Blynk.virtualWrite(V1, 255);

        ledState = true;

        ledOnTime = millis();

        // STATUS
        Blynk.virtualWrite(
            V2,
            "MOTION DETECTED");

        // ========================================
        // SEND NOTIFICATION
        // ========================================
        if (millis() - lastAlert >= ALERT_DELAY)
        {
            Serial.println(
                getTimeStamp() +
                " SENDING NOTIFICATIONS...");

            // BLYNK
            Blynk.logEvent(
                "motion_alert",
                "PHAT HIEN CHUYEN DONG");

            // TELEGRAM
            String message =
                "⚠️ CẢNH BÁO: Phát hiện chuyển động!";

            bot.sendMessage(
                CHAT_ID,
                message,
                "");

            lastAlert = millis();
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

    WiFi.mode(WIFI_STA);

    WiFi.setSleep(false);

    // TELEGRAM SSL
    secured_client.setInsecure();

    // PIN MODE
    pinMode(pirPin, INPUT);

    pinMode(buzzerPin, OUTPUT);

    digitalWrite(buzzerPin, LOW);

    // ============================================
    // PIR WARMUP
    // ============================================
    Serial.println(
        getTimeStamp() +
        " PIR warming up...");

    delay(20000);

    // ============================================
    // WIFI CONNECT
    // ============================================
    Serial.print(
        getTimeStamp() +
        " Connecting WiFi");

    WiFi.begin(ssid, pass);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);

        Serial.print(".");
    }

    Serial.println("\n" +
                   getTimeStamp() +
                   " WiFi Connected");

    Serial.print(
        getTimeStamp() +
        " IP Address: ");

    Serial.println(
        WiFi.localIP());

    // ============================================
    // BLYNK
    // ============================================
    Blynk.config(
        BLYNK_AUTH_TOKEN);

    Blynk.connect();

    // DEFAULT
    Blynk.virtualWrite(V0, 1);

    Blynk.virtualWrite(V1, 0);

    Blynk.virtualWrite(
        V2,
        "SYSTEM ACTIVE");

    // TIMER
    timer.setInterval(
        200L,
        checkPIR);

    Serial.println(
        getTimeStamp() +
        " SYSTEM READY");

    // ============================================
    // TELEGRAM START MESSAGE
    // ============================================
    bot.sendMessage(
        CHAT_ID,
        "✅ Hệ thống chống trộm đã khởi động!",
        "");
}

// ===================================================
// LOOP
// ===================================================
void loop()
{
    Blynk.run();

    timer.run();
}