/*
 * Project: Receiver (Ding9)
 * Description:
 *   - receives sensor data by 433MHz ASK or LoRa signals
 *   - saves them to local csv files
 *   - forwards some sensor data to Blynk and ThingSpeak
 *   - displays some sensor data on a touch display
 *   - provides a webserver to show sensor data in a browser
 *
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 * For details see: License.txt
 *
 * External code parts of TFT_eSPI:
 *   Copyright (c) 2022 Bodmer (https://github.com/Bodmer), FreeBSD License
 *   Copyright Limor Fried/Ladyada for Adafruit Industries, The MIT License (MIT)
 *   Copyright (c) 2012 Adafruit Industries, BSD License
 *   For details see externalCode.ino and License TFT-eSPI.txt
 *
 * Used external libraries from Arduino IDE Library Manager
 * - RCSwitch (by sui77,fingolfin)
 * - LoRa (by Sandeep Mistry)
 * - TFT_eSPI (by Bodmer)
 * - Blynk (by Volodymyr Shymanskyy)
 * - Adafruit Unified Sensor (by Adafruit)
 * - Adafruit BME280 Library (by Adafruit)
 *
 * Hardware:
 * - ESP-WROOM-32 NodeMCU (Arduino IDE Board manager: "ESP32 Dev Module")
 * - ILI9341 TFT with XPT2046-Touch
 * - PIR sensor AM312 to wakeup display from screensaver
 * - Passive buzzer
 * - RXB6 433MHz receiver (At the beginning I used a  MX-RM-5V, but its reception was not good enough)
 * - BME280 sensor for pressure, temperature and humidity
 * - Lora SX1278 Ra-02
 *
 * Beep codes (short = 1 kHz for 100ms & 100ms quiet time, default = 500 Hz for 200ms & 100ms quiet time, long = 250 Hz for 400ms & 100ms quiet time):
 *   default, short, default = LittleFS semaphore error
 *   short, default, default = LittleFS mount error
 *   default, default, default = SPI semaphore error
 *   1x short = Test sensor or a touch event
 *   1x default = After device reset (in setup function)
 *   1x long = When an error message is displayed
 *
 * History:
 * 20210829, Initial version
 * 20230120, Initial public version
 * 20230122, Start WiFi every noon, if not already started as part ot the message of the day (for the case that the WiFi on signal was missed)
 * 20230127, Add mini pie chart on web page for LittleFS usage
 * 20230205, Speedup info web page, semaphore protection for LittleFS in motd and info web page
 * 20230223, Update Blynk from 1.1 to 1.2
 * 20230311, Add missing "Bath OFF received" in display message
 * 20230407, Update arduino-esp32 from 2.0.5 to 2.0.7 (IDF 4.4.4)
 * 20230420, Add sensor 6 (wash machine) for beeing notified, when washing has finished
 * 20230505, Consolidate/rename Blynk events because Blynk in free plan limits to 5 events per device since 28.02.2023 (and reduces datastreams per template from 25 to 10)
 * 20230508, Send LoRa XOR response back to sender
 * 20230515, Add internal logfile on LittleFS partition
 * 20230515, Add initial support for sending data to ThingSpeak
 * 20230618, Remove unused column in CSV header
 * 20230827, Delete oldest sn*.csv file when LittleFS has to less free space
 * 20230906, Update code for Blynk 1.3.0
 * 20230926, Add support for Emil Lux 315606 power outlets
 * 20231007, Prevent delays while checking 433Mhz signals to avoid missed signals
 * 20231007, Remove Blynk for SolarPoweredSender sensor because Blynk in free plan reduces datastreams per template from 10 to 5 at 16.10.2023 (Second reduction in 2023, not nice)
 * 20231014, Add ISR for pir sensor
 * 20231110, Improve web page to show only existing CSV files
 * 20231111, Update arduino-esp32 from 2.0.7 to 2.0.14 (IDF 4.4.6), Update Blynk from 1.3.0 to 1.3.2
 * 20240517, Update arduino-esp32 from 2.0.14 to 2.0.16 (IDF 4.4.7), Fix wrong "Sensor 6 duplicate received" debug message
 * 20241002, Update arduino-esp32 from 2.0.16 to 3.0.5 (IDF 5.1.4), Changes for espnow&ledc, Update TFT_eSPI from 2.5.33 to 2.5.43
 * 20241010, Add "real" timestamps to display messages, fix xSemaphoreGive error in beep()
 * 20250105, Update arduino-esp32 from 3.0.5 to 3.1.1 (IDF v5.3.2),
 * 20250105, Fix missing buzzer tones
 * 20250105, Enable/Disable ESP-NOW by "define"
 * 20250105, Store line graph, last data set, mail alert and uptime to EEPROM to be restored after a reset
 * 20250105, Send uptime to Thingspeak
 * 20250221, Change certain global vars to volatile (when changed in different tasks). Unify var names
 * 20250222, Move defines to separate headerfile definitions.h
 * 20250222, Enable RTC WDT
 * 20250301, Create class spEEPROM for semaphore protected EEPROM access
 * 20250301, Add classes for display elements
 * 20250307, Show last display elements temperature, humidity and pressure in darker color, if no valid sensors values could not be received in last hour
 * 20260117, Replace chartjs-plugin-crosshair.js from index.html with hoverIndicator (Because of error "Uncaught (in promise) TypeError: Cannot read properties of undefined (reading 'enabled')" without changes in index.html)
 * 20260821, Add parity bit for sender 5 to detect 1-bit transmission errors
 * 20261107, Update arduino-esp32 from 3.1.1 to 3.3.11 (IDF v5.5.5)
 *           Do not use LoRa irq/callback anymore, because it causes device hangs after 30-60 days (SPI conflicts with display)
 *           Increase EEPROM size from 512 to 1024
 *           Increase stack for taskDisplay from 4400 to 4500
 *           Reset LoRa, if no signal received for two days
 *           Add button in info web page to reset min/max value and test the beeper
 *           Increase internal temperature resolution to .1 degree.
 *           - Sensor 1 sends 0.5 degree resolution => Signal format has changed!
 *           - Sensor 2 sends float and 0.1 degree resolution is used
 *           - Sensor 3 sends 1 degree resolution
 *           Add parity bit for sender 1, 3, 6 to detect 1-bit transmission errors => Signal format has changed!
 *           Move CSS webserver stuff in separate header file
 *           Add QR code for the WiFi ap mode (The word “QR Code” is registered trademark of DENSO WAVE INCORPORATED)
 *           Add button in info web page to start WiFi ap mode
 *           Move pir check to display task
 *           Replace humidity graph from sensor 1 in display with temperature graph from sensor 3
 * 20270101, Add 0-line to graph on display
 */

// Includes
#include "definitions.h"
#include "secrets.h"
#include <esp_log.h>
#include <core_version.h>
#include <ESPmDNS.h>
#include <RCSwitch.h> // Without setting "const unsigned int RCSwitch::nSeparationLimit = 1500;" in RCSwitch.cpp the signal for my Emil Lux 315606 power outlets are not or wrongly detected as "32bit Protocol: 2".
#include <WiFi.h>
#include <EEPROM.h>
#include <ArduinoOTA.h>
#include <rtc_wdt.h>
#ifdef ESPNOW_ENABLED
#include <esp_now.h>
#endif
#include <LoRa.h>

// For brownout check
#include "soc/rtc_cntl_reg.h"
#include "soc/soc.h"

#include <TFT_eSPI.h>
/* Don't forget to edit User_Setup.h from TFT_eSPI to define the pins:
// ###### EDIT THE PIN NUMBERS IN THE LINES FOLLOWING TO SUIT YOUR ESP32 SETUP   ######
#define TFT_DC 17
#define TFT_CS 22
#define TFT_RST 5
#define TFT_MOSI 23
#define TFT_MISO 19
#define TFT_CLK 18
#define TOUCH_CS 14
*/
#include <LittleFS.h>
#include <FS.h>
#include <rom/rtc.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include "sensordata.h"
#include <BlynkSimpleEsp32.h>
#include <HTTPClient.h>
#include <qrcode.h> // Builtin qrcode.h from Espressif (not QRCode from ricmoo)

#include "spEEPROM.h"

// Global variables

// Use only one cpu for our tasks to simplify interrupts and keeps CPU0 free for OS, WiFi ...
#if CONFIG_FREERTOS_UNICORE
  static const BaseType_t g_appCpu = 0;
#else
  static const BaseType_t g_appCpu = 1;
#endif

// Semaphore protected variables stored in EEPROM
spEEPROM_cstr g_WiFiSSID("",MAXSSIDLENGTH);
spEEPROM_cstr g_WiFiPassword("",MAXPASSWORDLENGTH,true);
spEEPROM_graph g_graph;
spEEPROM_byte g_mailAlert((byte) false);
spEEPROM_word g_uptime(0);
spEEPROM_sensorData g_lastDataset;
spEEPROM_sensorData g_minDataset;
spEEPROM_sensorData g_maxDataset;
spEEPROM_time_t g_last433MhzBathOn((time_t) 0);
spEEPROM_time_t g_last433MhzBathOff((time_t) 0);
spEEPROM_time_t g_last433MhzCafeOn((time_t) 0);
spEEPROM_time_t g_last433MhzCafeOff((time_t) 0);
spEEPROM_time_t g_last433MhzWiFiOn((time_t) 0);
spEEPROM_time_t g_last433MhzWiFiOff((time_t) 0);

RCSwitch g_433MHzRCSwitch = RCSwitch(); // 433MHz Receiver

volatile bool v_switchScreenSaverEnabled = true; // True, when screensaver switch is enabled
volatile bool v_switchSoundDisabled = false; // True, when buzzer switch is enabled
volatile bool v_switchPIREnabled = true; // True, when PIR sensor switch is enabled
volatile bool v_switchWiFiEnabled = true; // True, when WiFi switch is enabled
volatile bool v_WiFiSTAMode = false; // True, when WiFi station mode is running
volatile bool v_WiFiAPMode = false; // True, when WiFi accesspoint mode is running (if no WiFi credentials are found in EEPROM or the the device is powered on and WiFi fails)
volatile bool v_WiFiAPModePending = false; // True, when WiFi accesspoint mode is requested
volatile bool v_demoModeEnabled = false; // True, when Demo mode is enabled
volatile bool v_switchDemoModeEnabled = false; // True, when Demo mode switch is enabled
enum pendingStates { none, alert, clear }; // Mail alert states (none = Nothing to do, alert = Pending alert, clear = Pending clear alert )
volatile pendingStates v_pendingBlynkMailAlert = none; // pending events
enum beepTypes { DEFAULTBEEP, SHORTBEEP, LONGBEEP, HIGHSHORTBEEP, LASER }; // Beep types

volatile time_t v_lastNTPTime = 0; // Last NTP-Sync
volatile time_t v_firstNTPTime = 0; // First NTP-Sync

unsigned long g_lastWIFICheckMS = -SECS_PER_MIN * 1000; // Last WiFi check (Init value enables first check as soon as possible)

time_t g_nextWifiOn = 0; // Delayed WiFi start
bool g_timeSet = false; // Is time valid?
volatile bool v_touchedTFT = false; // Touch screen IRQ fired?
volatile bool v_detectedPIR = false; // PIR sensor IRQ fired?

Adafruit_BME280 g_BME280; // BME280 I2C module
volatile bool v_BME280ready = false; // True, when .begin for g_BME280 was successful

volatile int v_LoRaReceived = 0; // LoRa received bytes
volatile bool v_LoRaReady = false; // True, when LoRa receiver is initialized

WiFiServer g_server(80); // Webserver on port 80
byte g_buffer[1400]; // Buffer for webserver to improve low speed due TCP_NODELAY & Nagle's Algorithm

TFT_eSPI g_tft = TFT_eSPI(); // TFT-Display

// Handles for tasks
TaskHandle_t g_handleTaskWebServer = NULL;
TaskHandle_t g_handleTaskDisplay = NULL;

// Semaphores
SemaphoreHandle_t g_semaphoreSPIBus; // for SPI-Bus
SemaphoreHandle_t g_semaphoreLittleFS; // for LittleFS
SemaphoreHandle_t g_semaphoreBeep; // for buzzer
SemaphoreHandle_t g_semaphoreWebserver; // for Webserver
SemaphoreHandle_t g_semaphoreEEPROM; // for EEPROM
SemaphoreHandle_t g_semaphoreHistoryBuffer; // for history buffer

// Structure for a message to the display task
#define MAXMSGLENGTH 40
typedef struct {
   byte id = ID_NOP;
   time_t timeStamp = 0;
   char strData[ MAXMSGLENGTH+1 ] = "\0";
} DisplayMessage;

// Queues for the display
QueueHandle_t g_displayMsgQueue; // Messages
QueueHandle_t g_displayDatQueue; // Datasets

// List of last saved sensor data for internal purposes (e.g. debugging)
SensorDataBuffer g_dataHistoryBuffer;

// Newest sensor data
sensorData g_pendingSensorData;

// ISR for Touch-Interrupt (Primarily to reliably exit screensaver after touch)
void IRAM_ATTR TouchISR() {
  v_touchedTFT = true;
}

// ISR for pir sensor
void IRAM_ATTR PirISR() {
  v_detectedPIR = true;
}

// Send data to ThingSpeak
void sendToThingSpeak(float data,int field) {
  #define THINGSPEAKBASEURL "http://api.thingspeak.com/update"
  #define MAXSTRDATALENGTH 127
  char strData[MAXSTRDATALENGTH+1];
  HTTPClient http;

  if (!v_WiFiSTAMode) return;

  snprintf(strData,MAXSTRDATALENGTH+1,"api_key=%s&field%i=%.2f",THINGSPEAKAPIKEY,field,data);

  http.begin(THINGSPEAKBASEURL);

  // Specify content-type header
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  // Send HTTP POST request
  int httpResponseCode = http.POST(strData);
  http.end();

  SERIALDEBUG.print("Sent ");
  SERIALDEBUG.print(strData);
  SERIALDEBUG.print(" with responseCode ");
  SERIALDEBUG.println(httpResponseCode);
}

// callback when Blynk established a connection
BLYNK_CONNECTED() {
  DisplayMessage msg;

  SERIALDEBUG.println("Connected to Blynk");
  msg.id = ID_INFO;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"Connected to Blynk");
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
}

// When clients connects to AP
void onStationConnected(WiFiEvent_t event, WiFiEventInfo_t info) {
  DisplayMessage msg;

  msg.id = ID_INFO;
  snprintf(msg.strData,MAXMSGLENGTH+1,"Station %02X:%02X:%02X:%02X:%02X:%02X",
    info.wifi_ap_staconnected.mac[0],
    info.wifi_ap_staconnected.mac[1],
    info.wifi_ap_staconnected.mac[2],
    info.wifi_ap_staconnected.mac[3],
    info.wifi_ap_staconnected.mac[4],
    info.wifi_ap_staconnected.mac[5]);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  IPAddress IP = WiFi.softAPIP();

  msg.id = ID_QRCODE;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"http://%d.%d.%d.%d/cfg",IP[0],IP[1],IP[2],IP[3]);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
  msg.id = ID_INFO;
  snprintf(msg.strData,MAXMSGLENGTH+1,"URL http://%d.%d.%d.%d/cfg",IP[0],IP[1],IP[2],IP[3]);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  msg.id = ID_BEEP;
  time(&msg.timeStamp);
  msg.strData[0]='\0';
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
}

// Start WiFi in ap mode to configure WiFi
void startAPMode() {
  #define RANDOMPASSWORDLENGTH 8
  char strRandomPassword[RANDOMPASSWORDLENGTH+1];
  const char *strPasswordChars="abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ123456789";
  DisplayMessage msg;

  // Generate password
  for (int i=0;i<RANDOMPASSWORDLENGTH;i++) {
    strRandomPassword[i]=strPasswordChars[random(strlen(strPasswordChars))];
  }
  strRandomPassword[RANDOMPASSWORDLENGTH] = '\0';

  // Start AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(HOSTNAME,strRandomPassword);
  WiFi.onEvent(onStationConnected, ARDUINO_EVENT_WIFI_AP_STACONNECTED);
  delay(1000);

  // Show AP connection data on display
  msg.id = ID_QRCODE;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"WIFI:S:%s;T:WPA;P:%s;;",HOSTNAME,strRandomPassword);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  IPAddress IP = WiFi.softAPIP();
  msg.id = ID_INFO;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"Started WiFi access point");
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
  snprintf(msg.strData,MAXMSGLENGTH+1,"SSID %s", HOSTNAME);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
  snprintf(msg.strData,MAXMSGLENGTH+1,"Password %s", strRandomPassword);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  v_WiFiAPMode = true; // Enable /cfg-Site on webserver
  v_switchWiFiEnabled = true; // Enable WiFi switch

  // Start webserver
  g_server.begin();
  xSemaphoreGive( g_semaphoreWebserver );

  msg.id = ID_REFESHBUTTONS;
  time(&msg.timeStamp);
  msg.strData[0]='\0';
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
}

// Beep with passive buzzer
void beep(int type=DEFAULTBEEP) {
  // Timeout in millisecs for beep semaphore
  #define BEEP_SEMAPHORETIMEOUTMS 1000
  /* I had problems with ledc (At least with arduino-esp32 3.0.5 to 3.1.1):
   * Sometimes there was not output on BUZZER_PIN (ledcAttach and ledcWrite returns true)
   * A workaround seems to be to put ledcAttach and ledcWrite between
   * portENTER_CRITICAL() and portEXIT_CRITICAL()
   */
  portMUX_TYPE mutex = portMUX_INITIALIZER_UNLOCKED;

  // Use PWM to improve quality
  if (!v_switchSoundDisabled) {
    if (xSemaphoreTake( g_semaphoreBeep, BEEP_SEMAPHORETIMEOUTMS / portTICK_PERIOD_MS) == pdTRUE) {
      switch(type) {
        case DEFAULTBEEP: // 500 Hz for 200ms
          portENTER_CRITICAL(&mutex);
          ledcAttach(BUZZER_PIN,500,8);
          ledcWrite(BUZZER_PIN, 128);
          portEXIT_CRITICAL(&mutex);
          delay(200);
          ledcWrite(BUZZER_PIN, 0);
          ledcDetach(BUZZER_PIN);
          break;
        case SHORTBEEP: // 1 kHz for 100ms
        {
          portENTER_CRITICAL(&mutex);
          ledcAttach(BUZZER_PIN,1000,8);
          ledcWrite(BUZZER_PIN, 128);
          portEXIT_CRITICAL(&mutex);
          delay(100);
          ledcWrite(BUZZER_PIN, 0);
          ledcDetach(BUZZER_PIN);
          break;
        }
        case LONGBEEP: // 250 Hz for 400ms
          portENTER_CRITICAL(&mutex);
          ledcAttach(BUZZER_PIN,250,8);
          ledcWrite(BUZZER_PIN, 128);
          portEXIT_CRITICAL(&mutex);
          delay(400);
          ledcWrite(BUZZER_PIN, 0);
          ledcDetach(BUZZER_PIN);
          break;
        case HIGHSHORTBEEP: { // High and short beep
          portENTER_CRITICAL(&mutex);
          ledcAttach(BUZZER_PIN,5000,8);
          ledcWrite(BUZZER_PIN, 128);
          portEXIT_CRITICAL(&mutex);
          delay(100);
          ledcWrite(BUZZER_PIN, 0);
          ledcDetach(BUZZER_PIN);
          break;
        }
        case LASER: { // Laser like sound
          int i = 5000; // Start frequency in Hz (goes down to 300 Hz)
          int j = 300; // Start duration in microseconds (goes up to 5000 microseconds)
          ledcAttach(BUZZER_PIN,i,8);
          while (i>300) {
            i -=50;
            j +=50;
            ledcWriteTone(BUZZER_PIN,i);
            delayMicroseconds(j+1000);
          }
          ledcDetach(BUZZER_PIN);
          break;
        }
      }
      delay(100);
      xSemaphoreGive( g_semaphoreBeep );
    } else {
      SERIALDEBUG.println("Error: beep Semaphore Timeout");
    }
  }
}

// Append line to file (write header, if file is not existing)
byte appendToFile(char strFile[], char strData[], char strHeader[]) {
  bool newFile = false;
  int RC=0;
  if (xSemaphoreTake( g_semaphoreLittleFS, 10000 / portTICK_PERIOD_MS) == pdTRUE) {

    if (!LittleFS.exists(strFile)) newFile = true;

    fs::File file = LittleFS.open(strFile, "a");
    if (!file) {
      RC=2;
    } else {

      if (newFile) {
        if (!file.println(strHeader)) RC=3;
      }

      if ((RC==0) && (!file.println(strData))) RC=4;

      file.close();
    }
    xSemaphoreGive( g_semaphoreLittleFS );
  } else {
    SERIALDEBUG.println("Error: LittleFS Semaphore Timeout");
    beep();
    beep(SHORTBEEP);
    beep();
    RC=6;
  }
  return RC;
}

// Check if filename is valid for a CSV data file
bool isValidCSVFilename(const char *strFilename) {
  #define MAXSTRDATALENGTH 50
  char strData[MAXSTRDATALENGTH+1];
  int pos, i;

  // Check basics
  if (strFilename == NULL) return false;
  if (strlen(strFilename) != strlen(CSVLASTFILE)) return false;

  // Check root
  snprintf(strData,MAXSTRDATALENGTH+1,"%s",CSVBASEFOLDER);
  for (i=0;i<strlen(strData);i++) {
    if (toupper(strFilename[i]) != toupper(strData[i])) return false;
  }
  pos = i;

  // Check prefix
  snprintf(strData,MAXSTRDATALENGTH+1,"%s",CSVFILEPREFIX);
  for (i=0;i<strlen(strData);i++) {
    if (toupper(strFilename[pos+i]) != toupper(strData[i])) return false;
  }
  pos +=i;

  // Check numbers
  snprintf(strData,MAXSTRDATALENGTH+1,"%s",CSVLASTFILE);
  for (i=0;i<strlen(CSVLASTFILE)-strlen(CSVFILEPREFIX)-strlen(CSVBASEFOLDER)-4;i++) {
    if (strFilename[pos+i] < '0') return false;
    if (strFilename[pos+i] > '9') return false;
  }

  // Check extension
  for (i=strlen(strData)-4;i<strlen(strData);i++) {
    if (toupper(strFilename[i]) != toupper(strData[i])) return false;
  }
  return true;
}

// Reset ESP
void reset() {
  SERIALDEBUG.println("Reset...");
  for (int i=0;i<2;i++) {
    delay(1000);
  }
  ESP.restart();
}

#ifdef ESPNOW_ENABLED

// callback function for received ESP-NOW packages
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
  #define MAXMACLENGTH 17
  char strMac[MAXMACLENGTH+1];
  DisplayMessage msg;

  const uint8_t* mac_addr = info->src_addr;
  snprintf(strMac, MAXMACLENGTH+1, "%02x:%02x:%02x:%02x:%02x:%02x",mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  msg.id= ID_INFO;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"ESP-NOW from %s",strMac);
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
}

#endif

// Check free space and delete oldest CSV file, if free space is too low
void checkFreeSpace() {
  DisplayMessage msg;
  String filename, oldestFilename;
  fs::File dir;
  #define MAXSTRDATALENGTH 80
  char strData[MAXSTRDATALENGTH+1];

  if (xSemaphoreTake( g_semaphoreLittleFS, 1000 / portTICK_PERIOD_MS) == pdTRUE) {
    unsigned long usedBytes = LittleFS.usedBytes();
    unsigned long totalBytes = LittleFS.totalBytes();

    if (LittleFS.totalBytes() == 0) {
      SERIALDEBUG.println("Alert: 0 bytes total LittleFS");
      xSemaphoreGive( g_semaphoreLittleFS );
      return;
    }

    snprintf(msg.strData,MAXMSGLENGTH+1,"%d%% disk used",100 *usedBytes/totalBytes);
    msg.id= ID_INFO;
    time(&msg.timeStamp);
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

    if (totalBytes - usedBytes >=  MINFREESPACE_LittleFS) { // Nothing to do
      SERIALDEBUG.println("Freespace is OK");
      xSemaphoreGive( g_semaphoreLittleFS );
      return;
    }

    dir = LittleFS.open(CSVBASEFOLDER);
    if(!dir){
      SERIALDEBUG.println("Alert: Failed to open root directory");
      xSemaphoreGive( g_semaphoreLittleFS );
      return;
    }
    if(!dir.isDirectory()){
      SERIALDEBUG.println("Alert: root is not a directory");
      xSemaphoreGive( g_semaphoreLittleFS );
      return;
    }

    oldestFilename = CSVLASTFILE;
    filename = dir.getNextFileName();
    while (filename != "") {
      if (isValidCSVFilename(filename.c_str())) {
        if (filename < oldestFilename) { // Older file found?
          oldestFilename = filename;
        }
      }
      filename = dir.getNextFileName();
    }

    if (oldestFilename != CSVLASTFILE) { // At least one matching CSV file found?
      msg.id= ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Remove %s",oldestFilename.c_str());
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      LittleFS.remove(oldestFilename); // Delete file
    }
    xSemaphoreGive( g_semaphoreLittleFS );
  } else {
    SERIALDEBUG.println("Skip checking free space because could not get semaphore in 1 second");
  }
}

// Enable WiFi
void WiFiOn() {
  byte WiFiRetry=0;
  byte mac[6];
  #define MAXMACLENGTH 17
  char strMac[MAXMACLENGTH+1];
  DisplayMessage msg;
  IPAddress ip;
  char strWifiSSID[MAXSSIDLENGTH+1]="";
  char strWifiPassword[MAXPASSWORDLENGTH+1]="";

  g_WiFiSSID.getFromEEPROM(strWifiSSID);
  g_WiFiPassword.getFromEEPROM(strWifiPassword);

  if ((strlen(strWifiSSID)==0) && (!v_WiFiAPMode)) { // No WiFi config found in EEPROM
    SERIALDEBUG.println("Alert: no ssid configured");
    msg.id = ID_ALERT;
    time(&msg.timeStamp);
    snprintf(msg.strData,MAXMSGLENGTH+1,"No WiFi SSID configured");
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    startAPMode();
    return;
  } else if (!v_WiFiAPMode) {
    msg.id= ID_INFO;
    time(&msg.timeStamp);
    snprintf(msg.strData,MAXMSGLENGTH+1,"Startup WiFi to %s",strWifiSSID);
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

    WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);  // Fix to make setHostname working without delay
    WiFi.persistent(false);

    WiFi.begin(strWifiSSID, strWifiPassword);
    SERIALDEBUG.print("WiFi to ");
    SERIALDEBUG.print(strWifiSSID);
    // Clear password from RAM
    for (int i=0;i<strlen(strWifiPassword);i++) strWifiPassword[i] = '\0';

    WiFi.setHostname(HOSTNAME);

    while ((WiFi.status() != WL_CONNECTED) && (WiFiRetry <= 20)) {
      WiFiRetry++;
      delay(500);
      SERIALDEBUG.print(".");
    }

    if (WiFi.status() != WL_CONNECTED) { // Connection failed
      if (!g_timeSet) { // If time is not valid
        if (rtc_get_reset_reason(0)==12) { // SW_CPU_RESET => Reset
          SERIALDEBUG.println("Alert: WiFi timeout => Reset");
          msg.id = ID_ALERT;
          time(&msg.timeStamp);
          snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi timeout => reset");
          xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          vTaskDelay(2000 / portTICK_PERIOD_MS);
          reset();
        } else {
           // powered on and no WiFi is working => Goto ap mode to configure WiFi
          msg.id = ID_ALERT;
          time(&msg.timeStamp);
          snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi timeout => reconfig");
          xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          startAPMode();
          return;
        }
      } else {
        msg.id = ID_ALERT;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi timeout => continue");
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      }
    } else {
#ifdef ESPNOW_ENABLED
      // Init ESP-NOW
      if (esp_now_init() != ESP_OK) {
        msg.id = ID_ALERT;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"ESP-NOW failed");
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      } else {
        // Once ESP-NOW is successfully Init, we will register for recv CB to
        // get recv packer info
        esp_now_register_recv_cb(OnDataRecv);
      }
#endif
      // Show ip config
      SERIALDEBUG.println();
      SERIALDEBUG.print("Hostname: ");
      SERIALDEBUG.println(HOSTNAME);
      SERIALDEBUG.print("NTP-Server: ");
      SERIALDEBUG.println(NTPSERVER);
      SERIALDEBUG.print("IP: ");
      SERIALDEBUG.println(WiFi.localIP());
      SERIALDEBUG.print("Subnetmask: ");
      SERIALDEBUG.println(WiFi.subnetMask());
      SERIALDEBUG.print("Gateway: ");
      SERIALDEBUG.println(WiFi.gatewayIP());
      SERIALDEBUG.print("DNS: ");
      SERIALDEBUG.println(WiFi.dnsIP());
      WiFi.macAddress(mac);
      SERIALDEBUG.print("MAC: ");
      snprintf(strMac,MAXMACLENGTH+1,"%02X:%02X:%02X:%02X:%02X:%02X",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
      SERIALDEBUG.println(strMac);
      v_WiFiSTAMode = true;
      v_switchWiFiEnabled = true;

      msg.id = ID_REFESHBUTTONS;
      time(&msg.timeStamp);
      msg.strData[0]='\0';
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

      msg.id = ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Hostname %s",HOSTNAME);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

      ip = WiFi.localIP();
      snprintf(msg.strData,MAXMSGLENGTH+1,"IP %i.%i.%i.%i",ip[0],ip[1],ip[2],ip[3]);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

      snprintf(msg.strData,MAXMSGLENGTH+1,"MAC %s",strMac);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

      ArduinoOTA
      .onStart([]() {
        String type;
        if (ArduinoOTA.getCommand() == U_FLASH)
          type = "sketch";
        else // U_SPIFFS
          type = "filesystem";

        // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
        SERIALDEBUG.println("Start updating " + type);
      })
      .onEnd([]() {
        SERIALDEBUG.println("\nEnd");
      })
      .onProgress([](unsigned int progress, unsigned int total) {
        SERIALDEBUG.printf("Progress: %u%%\r", (progress / (total / 100)));
      })
      .onError([](ota_error_t error) {
        SERIALDEBUG.printf("Error[%u]: ", error);
        if (error == OTA_AUTH_ERROR) SERIALDEBUG.println("Auth Failed");
        else if (error == OTA_BEGIN_ERROR) SERIALDEBUG.println("Begin Failed");
        else if (error == OTA_CONNECT_ERROR) SERIALDEBUG.println("Connect Failed");
        else if (error == OTA_RECEIVE_ERROR) SERIALDEBUG.println("Receive Failed");
        else if (error == OTA_END_ERROR) SERIALDEBUG.println("End Failed");
      });

      ArduinoOTA.setPassword(OTAPASSWORD);

      ArduinoOTA.begin();

      if(!MDNS.begin(HOSTNAME)) { // mDNS after OTA, to avoid problems
        SERIALDEBUG.println("Error starting mDNS");
      } else {
        SERIALDEBUG.print("MDNS: ");
        SERIALDEBUG.print(HOSTNAME);
        SERIALDEBUG.println(".local");
      }
      Blynk.connect();
    }
  }
}

// Disable WiFi
void WiFiOff() {
  DisplayMessage msg;

  msg.id=ID_INFO;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"Shutdown WiFi");
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  msg.id=ID_NOQRCODE;
  time(&msg.timeStamp);
  msg.strData[0]='\0';
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  Blynk.disconnect();

  ArduinoOTA.end();
  SERIALDEBUG.println("Shutdown WiFi");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  v_WiFiSTAMode = false;
  v_WiFiAPMode = false;
  v_switchWiFiEnabled = false;

  msg.id = ID_REFESHBUTTONS;
  time(&msg.timeStamp);
  msg.strData[0]='\0';
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
}

// Daily status message
void showMotD() {
  static bool motdShown = false; // Daily message at noon displayed?

  DisplayMessage msg;
  time_t now;
  struct tm * ptrTimeinfo;

  if (g_timeSet) {
    time(&now);
    ptrTimeinfo = localtime ( &now );

    if (ptrTimeinfo->tm_hour == 12) { // Only at noon

      if (motdShown == false) {
        unsigned int uptime = esp_timer_get_time()/1000/1000/SECS_PER_DAY;
        if (uptime > g_uptime.getFromEEPROM()) {
          g_uptime.setToEEPROM(uptime);
        }
        if (uptime > 0) { // Send uptime to Thingspeak
          sendToThingSpeak(uptime,2);
        }
        msg.id = ID_INFO;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"Uptime %u days",uptime);
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

        // Check free space
        checkFreeSpace();

        // Start WiFi every noon, if not already started
        if ((WiFi.status() != WL_CONNECTED) && (g_nextWifiOn==0)) {
          SERIALDEBUG.println("It is noon and WiFi is not enabled => enable");
          g_nextWifiOn = now + SECS_PER_MIN * 5; // Power on WiFi in 5 minutes to give access point enough time for booting

          ptrTimeinfo = localtime(&g_nextWifiOn);
          msg.id=ID_INFO;
          time(&msg.timeStamp);
          snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi start at %02d:%02d",ptrTimeinfo->tm_hour,ptrTimeinfo->tm_min);
          xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
        }

        motdShown = true;
      }
    } else motdShown = false;
  }
}

void setup() {
  rtc_wdt_protect_off(); // Disable RTC WDT write protection
  //Set stage 0 to trigger a system reset after timeout
  rtc_wdt_set_stage(RTC_WDT_STAGE0, RTC_WDT_STAGE_ACTION_RESET_SYSTEM);
  rtc_wdt_set_time(RTC_WDT_STAGE0, 60000); // Timeout in milliseconds
  rtc_wdt_enable(); // Enable RTC WDT timer
  rtc_wdt_protect_on(); // Enable RTC WDT write protection

  DisplayMessage msg;

  SERIALDEBUG.begin(115200);

  SERIALDEBUG.print("ESP32 SDK: ");
  SERIALDEBUG.println(ESP.getSdkVersion());
  SERIALDEBUG.print("Compile time: ");
  SERIALDEBUG.println(__DATE__ " " __TIME__);

  EEPROM.begin(1024);

  g_semaphoreEEPROM = xSemaphoreCreateBinary();
  configASSERT( g_semaphoreEEPROM );
  xSemaphoreGive( g_semaphoreEEPROM );

  g_semaphoreWebserver = xSemaphoreCreateBinary();
  configASSERT( g_semaphoreWebserver );

  g_semaphoreHistoryBuffer = xSemaphoreCreateBinary();
  configASSERT( g_semaphoreHistoryBuffer );
  xSemaphoreGive( g_semaphoreHistoryBuffer );

  g_semaphoreBeep = xSemaphoreCreateBinary();
  configASSERT( g_semaphoreBeep );
  xSemaphoreGive( g_semaphoreBeep );

  beep(LASER);

  pinMode(TIRQ_PIN,INPUT);
  pinMode(TFT_LED,OUTPUT);
  digitalWrite(TFT_LED,HIGH);

  setupPIR();

  setupASKReceiver();

  // Set timezone to prevent wrong time after OTA resets until first NTP sync
  setenv("TZ", TIMEZONE, 1);
  tzset();

  g_displayMsgQueue = xQueueCreate(50,sizeof( DisplayMessage ) );
  configASSERT( g_displayMsgQueue );

  g_displayDatQueue = xQueueCreate(5,sizeof( sensorData ) );
  configASSERT( g_displayDatQueue );

  // Reset reason
  for (int i=0;i<ESP.getChipCores();i++) {
    switch (rtc_get_reset_reason(i))
    {
      case 1 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d POWERON_RESET",i);break;          /**<1, Vbat power on reset*/ // Normaler Einschaltvorgang durch Stromzufuhr
      case 3 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d SW_RESET",i);break;               /**<3, Software reset digital core*/
      case 4 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d OWDT_RESET",i);break;             /**<4, Legacy watch dog reset digital core*/
      case 5 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d DEEPSLEEP_RESET",i);break;        /**<5, Deep Sleep reset digital core*/
      case 6 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d SDIO_RESET",i);break;             /**<6, Reset by SLC module, reset digital core*/
      case 7 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d TG0WDT_SYS_RESET",i);break;       /**<7, Timer Group0 Watch dog reset digital core*/
      case 8 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d TG1WDT_SYS_RESET",i);break;       /**<8, Timer Group1 Watch dog reset digital core*/
      case 9 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d RTCWDT_SYS_RESET",i);break;       /**<9, RTC Watch dog Reset digital core*/
      case 10 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d INTRUSION_RESET",i);break;       /**<10, Intrusion tested to reset CPU*/
      case 11 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d TGWDT_CPU_RESET",i);break;       /**<11, Time Group reset CPU*/
      case 12 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d SW_CPU_RESET",i);break;          /**<12, Software reset CPU*/ // z.B. nach einem Flashvorgang
      case 13 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d RTCWDT_CPU_RESET",i);break;      /**<13, RTC Watch dog Reset CPU*/
      case 14 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d EXT_CPU_RESET",i);break;         /**<14, for APP CPU, reset by PRO CPU*/
      case 15 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d RTCWDT_BROWN_OUT_RESET",i);break;/**<15, Reset when the vdd voltage is not stable*/
      case 16 : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d RTCWDT_RTC_RESET",i);break;      /**<16, RTC Watch dog reset digital core and rtc module*/
      default : snprintf(msg.strData,MAXMSGLENGTH+1,"CPU%d NO_MEAN",i);
    }
    msg.id = ID_INFO;
    time(&msg.timeStamp);
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
  }

  setupBME280();

  setupLoRa();

  if (!LittleFS.begin(FORMAT_LittleFS_IF_FAILED)) {
    SERIALDEBUG.println("LittleFS mount failed");
    beep(SHORTBEEP);
    beep();
    beep(SHORTBEEP);
    reset();
  } else {
    SERIALDEBUG.println("LittleFS OK");

    msg.id = ID_INFO;
    time(&msg.timeStamp);
    snprintf(msg.strData,MAXMSGLENGTH+1,"Disk %dk from %dk used",LittleFS.usedBytes() / 1024, LittleFS.totalBytes() / 1024);
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
  }
  g_semaphoreLittleFS = xSemaphoreCreateBinary();
  configASSERT( g_semaphoreLittleFS );
  xSemaphoreGive( g_semaphoreLittleFS );

  // TFT
  g_tft.init();

  // Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);

  g_semaphoreSPIBus = xSemaphoreCreateBinary();
  configASSERT( g_semaphoreSPIBus );
  xSemaphoreGive( g_semaphoreSPIBus );

  xTaskCreatePinnedToCore(
    taskWebServer ,    // Function that should be called
    "taskWebServer",   // Name of the task (for debugging)
    3250,            // Stack size (bytes)
    NULL,            // Parameter to pass
    1,               // Task priority same as loop (Prio 0 would reduce webserver performance to ~50%)
    &g_handleTaskWebServer             // Task handle
    , g_appCpu
  );
  configASSERT( g_handleTaskWebServer );

  xTaskCreatePinnedToCore(
    taskDisplay ,    // Function that should be called
    "taskDisplay",   // Name of the task (for debugging)
    4500,            // Stack size (bytes)
    NULL,            // Parameter to pass
    0,               // Task priority
    &g_handleTaskDisplay             // Task handle
    , g_appCpu
  );
  configASSERT( g_handleTaskDisplay );

  msg.id = ID_INFO;
  time(&msg.timeStamp);
  snprintf(msg.strData,MAXMSGLENGTH+1,"Setup finished");
  xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

  SERIALDEBUG.print("Setup finished on core ");
  SERIALDEBUG.println(xPortGetCoreID());
}

void loop() {
  DisplayMessage msg;
  sensorData newSensorData, emptySensorData;
  #define MAXSTRDATALENGTH 127
  char strTempData[MAXSTRDATALENGTH+1];
  char strData[MAXSTRDATALENGTH+1];
  #define MAXFILENAMELENGHT 13
  char strFile[MAXFILENAMELENGHT+1];
  byte RC;
  struct tm timeinfo;
  time_t now;
  struct tm * ptrTimeinfo;
  byte maxLoops;
  static time_t lastStorageTime = -SECS_PER_HOUR;
  static unsigned long lastNTPSyncMS = -SECS_PER_HOUR * 1000;
  static unsigned long lastMotDCheckMS = 0;

  ArduinoOTA.handle();

  // Request to start WiFi ap mode
  if (v_WiFiAPModePending) {
    if (!v_WiFiAPMode) {
      if (xSemaphoreTake( g_semaphoreWebserver, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
        g_server.end();
        WiFiOff();
        startAPMode();
      } else {
        SERIALDEBUG.println("Error: Webserver Semaphore Timeout");
      }
    }
    v_WiFiAPModePending = false;
  }

  // Turn demo mode on/off, if changed by gui button
  if ((v_switchDemoModeEnabled && !v_demoModeEnabled) || (!v_switchDemoModeEnabled && v_demoModeEnabled)) {
    v_demoModeEnabled = !v_demoModeEnabled; // Invert mode
    msg.id = ID_INFO;
    time(&msg.timeStamp);
    if (v_demoModeEnabled) {
      snprintf(msg.strData,MAXMSGLENGTH+1,"Enter demo mode");
    } else {
      snprintf(msg.strData,MAXMSGLENGTH+1,"Exit demo mode");
    }
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    if (v_demoModeEnabled) {
      // Send empty data to display
      xQueueSend( g_displayDatQueue, ( void * ) &newSensorData, portMAX_DELAY );
    } else {
      // Clear queue to prevent mixing pending demo and real data
      xQueueReset( g_displayDatQueue );
    }
  }

  // Daily status message at noon
  if (millis() - lastMotDCheckMS >  SECS_PER_MIN * 1000) {
    showMotD();
    lastMotDCheckMS = millis();

    // Check for LoRa hang (Perhaps https://arduino.stackexchange.com/questions/94389/lora-sx1278-stops-receiving-after-a-short-time)
    if ((g_pendingSensorData.sensor5LastDataTime != 0) && !v_demoModeEnabled) {
      time(&now);
      if (now - g_pendingSensorData.sensor5LastDataTime > SECS_PER_DAY * 2) {
        Blynk.logEvent("alert","LoRa veraltet");
        resetLoRa();
      }
    }
  }
  if (!v_demoModeEnabled) {
    if(Blynk.connected()){ // Blynk, if only if connected, because the connection phase can block loop for several seconds
      Blynk.run();
      if (Blynk.connected()) {
        switch (v_pendingBlynkMailAlert) {
          case none:break;
          // resolveAllEvents and resolveEvent from v1.2.0 (formerly clearEvent in 1.1.0) worked until ~02/2023 and stopped working (perhaps part of "Essential changes to FREE plan!")
          // case clear:Blynk.resolveAllEvents("mailalert");break; // resolveAllEvents is only allowed every 15 minutes
          case alert:
            if (g_pendingSensorData.sensor5Vcc != NOVALIDVCCDATA)
              snprintf(strData,MAXSTRDATALENGTH+1,"Du hast Post... (Vcc=%.1fV)",g_pendingSensorData.sensor5Vcc/10.0f);
              else snprintf(strData,MAXSTRDATALENGTH+1,"Du hast Post...");
            Blynk.logEvent("info",strData); // Send to Blynk
            break;
        }
        v_pendingBlynkMailAlert = none;
      }
    } else {
      if ((WiFi.status() == WL_CONNECTED) && g_timeSet) { // Connection to Blynk lost, but WiFi connected and time available => restart WiFi and thus Blynk
        time(&now);
        msg.id = ID_INFO;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"Blynk lost=>Reset WiFi");
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
        SERIALDEBUG.println("Error: connection to Blynk lost=>Reset WiFi");
        if (xSemaphoreTake( g_semaphoreWebserver, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
          g_server.end();
          WiFiOff();
          WiFiOn();
          g_lastWIFICheckMS = millis() - SECS_PER_MIN * 1000 + 10 * 1000; // Check WiFi and NTP sync in 10 secs
          g_server.begin();
          xSemaphoreGive( g_semaphoreWebserver );
        } else {
          SERIALDEBUG.println("Error: Webserver Semaphore Timeout");
        }
      }
    }

    // Turn WiFi on/off if changed by gui button
    if (!v_switchWiFiEnabled && (v_WiFiSTAMode || v_WiFiAPMode)) {
      if (xSemaphoreTake( g_semaphoreWebserver, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
        g_server.end();
        WiFiOff();
      } else {
        SERIALDEBUG.println("Error: Webserver Semaphore Timeout");
      }
    }
    if (v_switchWiFiEnabled && !v_WiFiSTAMode) {
      WiFiOn();
      g_server.begin();
      g_lastWIFICheckMS = millis() - SECS_PER_MIN * 1000 + 10 * 1000; // Check WiFi and NTP sync in 10 secs
      lastNTPSyncMS = millis()-(SECS_PER_HOUR * 1000); // Allow next NTP sync as soon as possible
      xSemaphoreGive( g_semaphoreWebserver );
    }

    // WiFi check once per minute
    if (millis() - g_lastWIFICheckMS >  SECS_PER_MIN * 1000) {

      // When WiFi disconnected unexpectedly
      if (v_WiFiSTAMode && (WiFi.status() != WL_CONNECTED)) {
        msg.id = ID_INFO;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi lost=>Reset WiFi");
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
        SERIALDEBUG.println("Error: WiFi connection lost=>Reset WiFi");
        if (xSemaphoreTake( g_semaphoreWebserver, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
          g_server.end();
          WiFiOff();
          WiFiOn();
          g_server.begin();
          xSemaphoreGive( g_semaphoreWebserver );
        } else {
          SERIALDEBUG.println("Error: Webserver Semaphore Timeout");
        }
      }

      time(&now);
      // Switch on WiFi, if no time is known or if corresponding switch-on signal has been received
      ptrTimeinfo = localtime ( &now );
      if (!g_timeSet || ((g_nextWifiOn != 0) && (now - SECS_PER_MIN >= g_nextWifiOn))) {
        if (WiFi.status() != WL_CONNECTED) {
          WiFiOn();
          g_server.begin();
          lastNTPSyncMS = millis()-(SECS_PER_HOUR * 1000); // Allow next NTP sync as soon as possible
          xSemaphoreGive( g_semaphoreWebserver );
        }
        g_nextWifiOn = 0;
      }
      g_lastWIFICheckMS = millis();
    }

     // NTP sync once per hour
    if (millis() - lastNTPSyncMS > SECS_PER_HOUR * 1000) {
      time(&now);
      // Local time
      ptrTimeinfo = localtime ( &now );
      if (!g_timeSet || ((ptrTimeinfo->tm_hour>=8) && (ptrTimeinfo->tm_hour<=23))) { // Only during the day, when WiFi is switched on or when no time is known yet
        if (WiFi.status() == WL_CONNECTED) {
          SERIALDEBUG.println("NTP-Sync");

          // Set NTP to SNTP_OPMODE_POLL and set timezone. Start NTP sync
          configTime(0, 0, NTPSERVER);
          setenv("TZ", TIMEZONE, 1);
          tzset();

          if(!getLocalTime(&timeinfo)){ // Convert UTC-time to local time (timezone related). Timeout is 5s by default and occurs if the time-year is <= 2016 (according to esp32-hal-time.c)

            if (!g_timeSet){ // If no valid time => Reset
              msg.id = ID_ALERT;
              time(&msg.timeStamp);
              snprintf(msg.strData,MAXMSGLENGTH+1,"No NTP");
              xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
              SERIALDEBUG.println("Alert: Failed to obtain NTP time and no time known => Reset");

              delay(5000);
              reset();
            } else {
              msg.id = ID_INFO;
              time(&msg.timeStamp);
              snprintf(msg.strData,MAXMSGLENGTH+1,"No NTP");
              xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
              SERIALDEBUG.println("Error: Failed to obtain NTP time");
            }
          } else {
            time_t lastNTPTime = 0;
            time(&lastNTPTime);
            v_lastNTPTime = lastNTPTime;
            SERIALDEBUG.println(&timeinfo, "NTP-Time(Local TimeZone): %A, %B %d %Y %H:%M:%S");
            if (!g_timeSet) v_firstNTPTime = v_lastNTPTime;
            g_timeSet = true;
          }
        } else {
          SERIALDEBUG.println("Warning: no NTP without WiFi");
        }
        lastNTPSyncMS = millis();
      }
    }
  }

  readBME280();

  processDemoMode();

  if (g_timeSet || v_demoModeEnabled)  { // Only when time is valid or demo mode enabled
    time(&now);
    ptrTimeinfo = localtime(&now); // Local time

    // Save sensor data once per hour at minute 0 to csv file, when data are available
    if ((now - lastStorageTime > SECS_PER_HOUR - SECS_PER_MIN) && (ptrTimeinfo->tm_min==0) &&
      !( (g_pendingSensorData.sensor1LastDataTime == 0) && (g_pendingSensorData.sensor2LastDataTime == 0)
      && (g_pendingSensorData.sensor3LastDataTime == 0) ) && !v_demoModeEnabled)  {
      SERIALDEBUG.println("Save data to storage");

      newSensorData = g_pendingSensorData;
      newSensorData.time = now;

      // UTC time to create file name for csv
      ptrTimeinfo = gmtime ( &now );
      snprintf(strFile,MAXFILENAMELENGHT+1,"%s%s%04d%02d.csv",CSVBASEFOLDER,CSVFILEPREFIX,ptrTimeinfo->tm_year + 1900,ptrTimeinfo->tm_mon + 1);

      // Timestamp string
      snprintf(strData,MAXSTRDATALENGTH+1,"%04d-%02d-%02dT%02d:%02d:00.000Z",
        ptrTimeinfo->tm_year + 1900,
        ptrTimeinfo->tm_mon + 1,
        ptrTimeinfo->tm_mday,
        ptrTimeinfo->tm_hour,
        ptrTimeinfo->tm_min
      );
      // Append sensor 1 data to string
      if ((newSensorData.sensor1LowBattery != NOVALIDLOWBATTERY)
        && (newSensorData.sensor1Temperature != NOVALIDTEMPERATUREDATA)
        && (newSensorData.sensor1Humidity != NOVALIDHUMIDITYDATA)) {
        snprintf(strTempData,MAXSTRDATALENGTH+1,"%s;%d;%d,%d;%d",strData,
          newSensorData.sensor1LowBattery,
          newSensorData.sensor1Temperature/10,
          newSensorData.sensor1Temperature%10,
          newSensorData.sensor1Humidity
          );
      } else {
        snprintf(strTempData,MAXSTRDATALENGTH+1,"%s;;;",strData);
      }
      snprintf(strData,MAXSTRDATALENGTH+1,strTempData);
      // Append sensor 2 data to string
      if ((newSensorData.sensor2Temperature != NOVALIDTEMPERATUREDATA)
        && (newSensorData.sensor2Humidity != NOVALIDHUMIDITYDATA)
        && (newSensorData.sensor2Pressure != NOVALIDPRESSUREDATA)){
        snprintf(strTempData,MAXSTRDATALENGTH+1,"%s;%d,%d;%d;%d",strData,
          newSensorData.sensor2Temperature/10,
          newSensorData.sensor2Temperature%10,
          newSensorData.sensor2Humidity,
          newSensorData.sensor2Pressure
          );
        // Send sensor 2 to Blynk (because sensor 2 is builtin and has always data)
        Blynk.virtualWrite(V5, newSensorData.sensor2Temperature/10.0f);
        Blynk.virtualWrite(V6, newSensorData.sensor2Humidity);
        Blynk.virtualWrite(V3, newSensorData.sensor2Pressure);
      } else {
        snprintf(strTempData,MAXSTRDATALENGTH+1,"%s;;;",strData);
      }
      snprintf(strData,MAXSTRDATALENGTH+1,strTempData);
      // Append sensor 3 data to string
      if ((newSensorData.sensor3LowBattery != NOVALIDLOWBATTERY)
        && (newSensorData.sensor3Temperature != NOVALIDTEMPERATUREDATA)
        && (newSensorData.sensor3Humidity != NOVALIDHUMIDITYDATA)) {
        snprintf(strTempData,MAXSTRDATALENGTH+1,"%s;%d;%d;%d;%d,%d;%d",strData,
          newSensorData.sensor3LowBattery,
          newSensorData.sensor3Switch1,
          newSensorData.sensor3Switch2,
          newSensorData.sensor3Temperature/10,
          newSensorData.sensor3Temperature%10,
          newSensorData.sensor3Humidity
          );
      } else {
        snprintf(strTempData,MAXSTRDATALENGTH+1,"%s;;;;;",strData);
      }
      snprintf(strData,MAXSTRDATALENGTH+1,strTempData);

      SERIALDEBUG.println(strData);
      // Append string to csv file
      RC=appendToFile(strFile,strData,"Time;Lowbat_stairs;T_stairs;H_stairs;T_room;H_room;P_room;Lowbat_window;S1_window;S2_window;T_window;H_window");
      if (RC != 0) {
        SERIALDEBUG.print("Error: file write error: ");
        SERIALDEBUG.println(RC);
        msg.id=ID_ALERT;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"file write error %i",RC);
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      } else {
        // Send data to display, if save to csv was successful
        xQueueSend( g_displayDatQueue, ( void * ) &newSensorData, portMAX_DELAY );
      }

      // Save data to HistoryBuffer for debugging...
      xSemaphoreTake( g_semaphoreHistoryBuffer, portMAX_DELAY );
      if (g_dataHistoryBuffer.isFull()) { g_dataHistoryBuffer.removeFirst(); }
      bool RC = g_dataHistoryBuffer.addLast(newSensorData);
      xSemaphoreGive( g_semaphoreHistoryBuffer );
      if (!RC) {
        msg.id=ID_INFO;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"History add fails");
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      }

      // Prevent rarely sensor data from hourly reset
      emptySensorData.sensor4LastDataTime = g_pendingSensorData.sensor4LastDataTime;
      emptySensorData.sensor4LowBattery = g_pendingSensorData.sensor4LowBattery;
      emptySensorData.sensor4Vcc = g_pendingSensorData.sensor4Vcc;
      emptySensorData.sensor4Runtime = g_pendingSensorData.sensor4Runtime;

      emptySensorData.sensor5LastDataTime = g_pendingSensorData.sensor5LastDataTime;
      emptySensorData.sensor5LowBattery = g_pendingSensorData.sensor5LowBattery;
      emptySensorData.sensor5Vcc = g_pendingSensorData.sensor5Vcc;
      emptySensorData.sensor5Switch1 = g_pendingSensorData.sensor5Switch1;
      emptySensorData.sensor5PCI1 = g_pendingSensorData.sensor5PCI1;

      emptySensorData.sensor6LastDataTime = g_pendingSensorData.sensor6LastDataTime;
      emptySensorData.sensor6LowBattery = g_pendingSensorData.sensor6LowBattery;
      emptySensorData.sensor6Vcc = g_pendingSensorData.sensor6Vcc;

      // Reset pending sensor data
      g_pendingSensorData = emptySensorData;
      time(&lastStorageTime);
    }

    // ASK 433 MHz signals
    checkForASKSignals();

    // LoRa signals
    checkForLoRaSignals();
  }

  rtc_wdt_feed();

  vTaskDelay(10 / portTICK_PERIOD_MS); // Give lower priority tasks a chance
}
