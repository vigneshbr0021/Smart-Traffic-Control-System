/*
=========================================================
SMART TRAFFIC CONTROL SYSTEM (FIXED VERSION)
ESP32 DEVKIT V1 + BLUETOOTH + NRF24L01
=========================================================
Bluetooth name: ESP32_TRAFFIC_SYSTEM

COMMANDS (not case sensitive):
  AUTO       Smart mode: green time depends on IR sensors
  NORMAL     Fixed timing cycle, ignores IR sensors
  NORTH / SOUTH / EAST / WEST   Hold that direction green
  EMERGENCY  Hold NORTH green (emergency priority)
  ALLRED     All signals red
  STATUS     Show mode, signal and IR readings
  HELP       List commands

IR SENSOR NOTE:
  Most IR modules output LOW when they detect something.
  If your logic is reversed, change IR_ACTIVE_LEVEL to HIGH.
=========================================================
*/

#include <SPI.h>
#include <RF24.h>
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled. Select board: ESP32 Dev Module
#endif

BluetoothSerial SerialBT;
RF24 radio(4, 5);   // CE = GPIO4, CSN = GPIO5

// ---------------- SETTINGS ----------------
#define IR_ACTIVE_LEVEL LOW          // level meaning "vehicle detected"

const unsigned long MIN_GREEN    = 4000;   // AUTO: no traffic
const unsigned long MAX_GREEN    = 8000;   // AUTO: traffic detected
const unsigned long NORMAL_GREEN = 6000;   // NORMAL mode
const unsigned long YELLOW_TIME  = 2000;

// ---------------- PINS (index 0=N, 1=S, 2=E, 3=W) ----------------
const uint8_t IR_PINS[4]  = {34, 35, 32, 33};
const uint8_t RED_PINS[4] = {13, 27, 17, 2};
const uint8_t YEL_PINS[4] = {12, 26, 16, 21};
const uint8_t GRN_PINS[4] = {14, 25, 15, 22};
const char* DIR_NAMES[4]  = {"NORTH", "SOUTH", "EAST", "WEST"};

// ---------------- STATE ----------------
enum Mode  { MODE_AUTO, MODE_NORMAL, MODE_MANUAL, MODE_EMERGENCY, MODE_ALLRED };
enum Phase { PH_GREEN, PH_YELLOW };

Mode  mode  = MODE_AUTO;
Phase phase = PH_GREEN;

int currentDir = 0;                 // direction currently showing green/yellow
int targetDir  = 0;                 // direction requested by manual/emergency
unsigned long phaseStart    = 0;
unsigned long greenDuration = 0;
unsigned long lastStatus    = 0;

String btBuffer = "";
String usbBuffer = "";

// ---------------- HELPERS ----------------
void say(const String &s)
{
  Serial.println(s);
  SerialBT.println(s);
}

bool vehicleAt(int d)
{
  return digitalRead(IR_PINS[d]) == IR_ACTIVE_LEVEL;
}

bool holding()
{
  return (mode == MODE_MANUAL || mode == MODE_EMERGENCY);
}

const char* modeName()
{
  switch (mode)
  {
    case MODE_AUTO:      return "AUTO";
    case MODE_NORMAL:    return "NORMAL";
    case MODE_MANUAL:    return "MANUAL";
    case MODE_EMERGENCY: return "EMERGENCY";
    case MODE_ALLRED:    return "ALLRED";
  }
  return "?";
}

String irText()
{
  String s = "";
  for (int i = 0; i < 4; i++)
  {
    s += "IR";
    s += (i + 1);
    s += ":";
    s += digitalRead(IR_PINS[i]);
    if (i < 3) s += " ";
  }
  return s;
}

// ---------------- LIGHT CONTROL ----------------
void setAllRed()
{
  for (int i = 0; i < 4; i++)
  {
    digitalWrite(RED_PINS[i], HIGH);
    digitalWrite(YEL_PINS[i], LOW);
    digitalWrite(GRN_PINS[i], LOW);
  }
}

void startGreen(int d)
{
  setAllRed();
  digitalWrite(RED_PINS[d], LOW);
  digitalWrite(GRN_PINS[d], HIGH);

  currentDir = d;
  phase = PH_GREEN;
  phaseStart = millis();

  if (mode == MODE_AUTO)
    greenDuration = vehicleAt(d) ? MAX_GREEN : MIN_GREEN;
  else
    greenDuration = NORMAL_GREEN;

  say(String(DIR_NAMES[d]) + " GREEN");
}

void startYellow()
{
  setAllRed();
  digitalWrite(RED_PINS[currentDir], LOW);
  digitalWrite(YEL_PINS[currentDir], HIGH);

  phase = PH_YELLOW;
  phaseStart = millis();

  say(String(DIR_NAMES[currentDir]) + " YELLOW");
}

// Runs every loop, never blocks
void updateSignal()
{
  if (mode == MODE_ALLRED) return;

  unsigned long now = millis();

  if (phase == PH_GREEN)
  {
    if (holding())
    {
      if (currentDir != targetDir) startYellow();   // switch to requested direction
      return;                                       // otherwise stay green
    }

    if (now - phaseStart >= greenDuration) startYellow();
  }
  else // PH_YELLOW
  {
    if (now - phaseStart >= YELLOW_TIME)
    {
      int next = holding() ? targetDir : (currentDir + 1) % 4;
      startGreen(next);
    }
  }
}

// ---------------- COMMANDS ----------------
void sendStatus()
{
  say(String("MODE:") + modeName() + "  SIGNAL:" + DIR_NAMES[currentDir] +
      (phase == PH_GREEN ? " GREEN" : " YELLOW") + "  " + irText());
}

void handleCommand(String cmd)
{
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  Serial.println("Command: " + cmd);

  bool wasAllRed = (mode == MODE_ALLRED);

  if (cmd == "AUTO")
  {
    mode = MODE_AUTO;
    say("AUTO MODE ENABLED");
  }
  else if (cmd == "NORMAL")
  {
    mode = MODE_NORMAL;
    say("NORMAL MODE ENABLED");
  }
  else if (cmd == "NORTH" || cmd == "SOUTH" || cmd == "EAST" || cmd == "WEST")
  {
    mode = MODE_MANUAL;
    for (int i = 0; i < 4; i++)
      if (cmd == DIR_NAMES[i]) targetDir = i;
    say(cmd + " GREEN REQUESTED");
  }
  else if (cmd == "EMERGENCY")
  {
    mode = MODE_EMERGENCY;
    targetDir = 0;
    say("EMERGENCY MODE ENABLED - NORTH PRIORITY");
  }
  else if (cmd == "ALLRED")
  {
    mode = MODE_ALLRED;
    setAllRed();
    say("ALL SIGNALS RED");
  }
  else if (cmd == "STATUS")
  {
    sendStatus();
  }
  else if (cmd == "HELP")
  {
    say("AUTO NORMAL NORTH SOUTH EAST WEST EMERGENCY ALLRED STATUS");
  }
  else
  {
    say("INVALID COMMAND");
  }

  // Leaving ALLRED: light something up again
  if (wasAllRed && mode != MODE_ALLRED)
    startGreen(holding() ? targetDir : 0);
}

// Reads characters without blocking, accepts \n or \r line endings
void readCommands(Stream &s, String &buf)
{
  while (s.available())
  {
    char c = s.read();

    if (c == '\n' || c == '\r')
    {
      if (buf.length() > 0)
      {
        handleCommand(buf);
        buf = "";
      }
    }
    else if (buf.length() < 32)
    {
      buf += c;
    }
  }
}

// ---------------- SETUP ----------------
void setup()
{
  Serial.begin(115200);

  SerialBT.begin("ESP32_TRAFFIC_SYSTEM");
  Serial.println("Bluetooth started: ESP32_TRAFFIC_SYSTEM");

  // IR inputs (GPIO34/35 have no internal pull-up)
  pinMode(IR_PINS[0], INPUT);
  pinMode(IR_PINS[1], INPUT);
  pinMode(IR_PINS[2], INPUT_PULLUP);
  pinMode(IR_PINS[3], INPUT_PULLUP);

  for (int i = 0; i < 4; i++)
  {
    pinMode(RED_PINS[i], OUTPUT);
    pinMode(YEL_PINS[i], OUTPUT);
    pinMode(GRN_PINS[i], OUTPUT);
  }

  setAllRed();

  if (!radio.begin())
  {
    Serial.println("NRF24L01 NOT DETECTED");
  }
  else
  {
    Serial.println("NRF24L01 Connected");
    radio.setPALevel(RF24_PA_LOW);
  }

  startGreen(0);   // begin the cycle at NORTH
  say("SMART TRAFFIC SYSTEM STARTED - type HELP");
}

// ---------------- LOOP ----------------
void loop()
{
  readCommands(SerialBT, btBuffer);   // phone commands
  readCommands(Serial, usbBuffer);    // USB serial monitor commands

  updateSignal();

  // Print status to USB only, once per second
  if (millis() - lastStatus >= 1000)
  {
    lastStatus = millis();
    Serial.println(String("[") + modeName() + "] " + irText());
  }
}