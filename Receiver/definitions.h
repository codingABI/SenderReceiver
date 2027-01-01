/* ----------- Headerfile for global defines ----------
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 */
#pragma once

// Enable/Disable some device functions
//#define ESPNOW_ENABLED // Currently we does not need ESP-NOW and need to uncomment this line to enable ESP-NOW
#define DEBUG false // true for Serial.print
#define SERIALDEBUG if (DEBUG) Serial

// Blynk defines (must be defined before #include <BlynkSimpleEsp32.h>)
#if DEBUG == true
  #define BLYNK_PRINT Serial
#endif
#define BLYNK_NO_BUILTIN
#define BLYNK_NO_FANCY_LOGO

#define RCSIGNATURE (0b00111UL << 27) // Signature for 32-bit 433MHz signals (only the first 5 bits are the signature)
#define SECS_PER_MIN 60
#define SECS_PER_HOUR 3600
#define SECS_PER_DAY 86400
#define LORAPROTOCOL 99 // Marks a signal as LoRa signal in checkSignal()

#define MAXSSIDLENGTH 30 // Maximum length of the WiFi SSID
#define MAXPASSWORDLENGTH 30 // Maximum length of the WiFi password
#define GRAPHDATAMAXITEMS 48 // Number of points for the line graph. 48 is a step size of 5 pixel (Width-1)/(GRAPHDATAMAXITEMS-1)

// Maximum number of consecutive notifications to Blynk in case of battery warning of a sensor
#define MAXLOWBATTERYNOTIFICATIONS 3

// I/O-PINs
#define BUZZER_PIN 27
#define PIR_PIN 4
#define RCSWITCH_PIN GPIO_NUM_35
// I2C
#define SDA_PIN 32
#define SCL_PIN 33
// LoRa (SPI MOSI=23, MISO=19, CLK=18, same pins as the TFT)
#define LORA_NSS 26
#define LORA_RST 21
#define LORA_IRQ 34
// TFT (Pins definitions for TFT see User_Setup.h in TFT_eSPI)
#define TFT_LED 16
#define TIRQ_PIN 25

// Message IDs for display task
#define ID_NOP 0 // Do noting/Initial state
#define ID_ALERT 1 // Power on display and show message
#define ID_INFO 2 // Show message
#define ID_DISPLAYON 3 // Power on display
#define ID_REFESHBUTTONS 4 // Refresh switch buttons
#define ID_BEEP 5 // Beep
#define ID_RESETMINMAX 6 // Reset min max values
#define ID_QRCODE 7 // Display WiFi QR code
#define ID_NOQRCODE 8 // Hide WiFi QR code

// Time in MS, after the display will be blanked because of inactivity
#define SCREENSAVERMS 20000

#define TIMEZONE "CET-1CEST,M3.5.0/02,M10.5.0/03" // Timezone for Germany
#define NTPSERVER "fritz.box" // "pool.ntp.org" // Configured NTP server

#define FORMAT_LittleFS_IF_FAILED false // Set to true if you want to format LitteFS on a new device
#define MINFREESPACE_LittleFS (200*1024) // Below this free space level we need to delete oldest csv files

// Internal logfile on LittleFS partition
#define LOGFILE "/logfile.csv"
#define BACKUPLOGFILE "/backuplogfile.csv"
#define MAXLOGFILESIZE (32*1024)

// CSV data files
#define CSVBASEFOLDER "/"
#define CSVFILEPREFIX "sn"
#define CSVLASTFILE  "/sn999999.csv"
