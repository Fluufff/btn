#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

#define LED_PIN 27

// smol btn
//#define BTN_PIN 32
// big click btn
#define BTN_PIN 33

#define WIFI_SSID ""
#define WIFI_PASSWORD ""

// Telegram BOT Token (Get from Botfather)
#define BOT_TOKEN ""

// Use @myidbot (IDBot) to find out the chat ID of an individual or a group
// Also note that you need to click "start" on a bot before it can
// message you
#define CHAT_ID "-1003134557856"

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

int button_press_waittime_ms = 60000; // 60 sec minimum between messages to reg
int loop_interval = 100;

enum State {
  WAITING,
  SENDING,
  SENT
};
enum State current_state = WAITING;
unsigned long last_state_change = 0;

unsigned long last_interrupt_time = 0;
void buttonpress() {
  unsigned long interrupt_time = millis();
  if (interrupt_time - last_interrupt_time > button_press_waittime_ms || last_interrupt_time == 0) {
    last_interrupt_time = interrupt_time;
    newstate(State::SENDING);
  }
}

void newstate(enum State s) {
  switch (s) {
    case State::WAITING:
      Serial.println("changing state to WAITING");
      break;
    case State::SENDING:
      Serial.println("changing state to SENDING");
      break;
    case State::SENT:
      Serial.println("changing state to SENT");
      break;
  }
  current_state = s;
  last_state_change = millis();
}


bool ledstate = LOW;
int lastchange = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), buttonpress, CHANGE);

  Serial.println();

  Serial.print("Connecting to Wifi SSID ");
  Serial.print(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT); // Add root certificate for api.telegram.org
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    ledstate = !ledstate;
    digitalWrite(LED_PIN, ledstate);
    delay(500);
  }
  Serial.print("\nWiFi connected. IP address: ");
  Serial.println(WiFi.localIP());
  ledstate = LOW;
  digitalWrite(LED_PIN, LOW);
  delay(200);
  digitalWrite(LED_PIN, HIGH);
  delay(200);
  digitalWrite(LED_PIN, LOW);
  delay(200);
  digitalWrite(LED_PIN, HIGH);
  delay(200);
  digitalWrite(LED_PIN, LOW);
  delay(200);
}

void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    Serial.print("sending message to ");
    Serial.println(bot.messages[i].chat_id);
//    bool success = bot.sendMessage(bot.messages[i].chat_id, bot.messages[i].text, "");
    bool success = bot.sendMessage(bot.messages[i].chat_id, "beep boop I'm just a button", "");
    if (success) {
      Serial.println("echo success");
    } else {
      Serial.println("echo fail");
    }
  }
}

const unsigned long BOT_MTBS = 10000; // mean time between scan messages
unsigned long bot_lasttime; // last time messages' scan has been done
void loop() {
  if (current_state == State::SENDING) {
    Serial.println("trying to send");
    bool success = bot.sendMessage(CHAT_ID, "Reg has been summoned by the button", "");
    if (success) {
      Serial.println("message sent");
      newstate(State::SENT);
    } else {
      Serial.println("message NOT sent");
      newstate(State::WAITING);
      last_interrupt_time = 0;
    }
  }

  int blink_delay_ms = 0;
  switch (current_state) {
    case State::WAITING:
      if (ledstate == LOW) {
        blink_delay_ms = 10000;
      } else {
        blink_delay_ms = 100;
      }
      break;
    case State::SENDING:
      blink_delay_ms = 1000;
      break;
    case State::SENT:
      if (millis() - last_state_change > button_press_waittime_ms) {
        newstate(State::WAITING);
      } else {
        blink_delay_ms = 200;
      }
      break;
  }

// log messages. for debugging to get correct group IDs
//  if (millis() - bot_lasttime > BOT_MTBS) {
//    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
//
//    while (numNewMessages) {
//      Serial.print("got messages: ");
//      Serial.println(numNewMessages);
//      handleNewMessages(numNewMessages);
//      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
//    }
//
//    bot_lasttime = millis();
//  }

  if (blink_delay_ms != 0) {
    if (lastchange > blink_delay_ms) {
//      Serial.print("blink ");
//      Serial.println(blink_delay_ms);
      lastchange = 0;
      ledstate = !ledstate;
      digitalWrite(LED_PIN, ledstate);
    }
  }
  lastchange += loop_interval;
  delay(loop_interval);
}
