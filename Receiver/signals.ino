/* ----------- Stuff for receiving signals and and sensor data ----------
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 */

// Check unsigned long value for odd parity
bool checkUnsignedLongOddParity(unsigned long value) {
  bool odd = false;
  for (byte i=0; i<32; i++) {
    if ((value >> i) & 1) odd = !odd;
  }
  return (odd);
}

// Setup PIR sensor
void setupPIR() {
  pinMode(PIR_PIN,INPUT);
  attachInterrupt(PIR_PIN, PirISR, RISING); // Enable touch IRQ
}

// Setup BME280 sensor
void setupBME280() {
  DisplayMessage msg;
  // I2C for BME280 sensor
  Wire.begin(SDA_PIN,SCL_PIN);
  if (!g_BME280.begin(0x76,&Wire)) {
    msg.id = ID_ALERT;
    time(&msg.timeStamp);
    snprintf(msg.strData,MAXMSGLENGTH+1,"BME280 not found");
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    v_BME280ready = false;
  } else v_BME280ready = true;
}

// Setup LoRA receiver
void setupLoRa() {
  DisplayMessage msg;
  // LoRa
  LoRa.setPins(LORA_NSS, LORA_RST);
  if (!LoRa.begin(433E6)) { //433E6 433 MHz
    msg.id = ID_ALERT;
    time(&msg.timeStamp);
    snprintf(msg.strData,MAXMSGLENGTH+1,"LoRa not found");
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    v_LoRaReady = false;
  } else {
    LoRa.setSyncWord(0xA5);
    // Put the radio into receive mode
    LoRa.receive();
    v_LoRaReady = true;
  }
}

// Reset LoRA receiver
void resetLoRa() {
  v_LoRaReady = false;
  g_pendingSensorData.sensor5LastDataTime = 0; // Reset timestamp
  LoRa.end();
  setupLoRa();
}

// Setup ASK receiver
void setupASKReceiver() {
  pinMode(RCSWITCH_PIN, INPUT);
  g_433MHzRCSwitch.enableReceive(digitalPinToInterrupt(RCSWITCH_PIN));
}

// Parse received signal
void checkSignal(unsigned long received, unsigned int bitlength, unsigned int protocol) {
  DisplayMessage msg;
  int id, lowBattery;
  static unsigned long lastUnknownReceived = 0;
  static bool duplicateWarned = false;
  int receivedInt;
  float receivedFloat;
  time_t now;
  struct tm * ptrTimeinfo;
  #define MAXSTRDATALENGTH 127
  char strData[MAXSTRDATALENGTH+1];
  bool unknownReceived;
  static byte sensor1LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;
  static byte sensor3LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;
  static byte sensor5LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;
  static byte sensor6LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;
  enum messageType { STARTMESSAGE, ENDMESSAGE, TESTMESSAGE };

  time(&now);
  unknownReceived = true;

  SERIALDEBUG.println("Received ");
  SERIALDEBUG.println(received);

  if (received==0) return;

  if (received==14766972) { // WiFi off signal
    unknownReceived = false;
    if (now - g_last433MhzWiFiOff.getFromEEPROM() > SECS_PER_MIN) { // Accept only one signal per minute
      SERIALDEBUG.println("WiFi OFF received");
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi OFF received");
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      g_last433MhzWiFiOff.setToEEPROM(now);

      if (WiFi.status() == WL_CONNECTED) {
        if (xSemaphoreTake( g_semaphoreWebserver, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
          g_server.end();
          WiFiOff();
          g_nextWifiOn = 0;
        } else {
          SERIALDEBUG.println("Error: Webserver Semaphore Timeout");
        }
      }
    }
  }

  if (received==1381716) { // Bath off signal
    unknownReceived = false;
    if (now - g_last433MhzBathOff.getFromEEPROM() > SECS_PER_MIN) { // Accept only one signal per minute
      SERIALDEBUG.println("Bath OFF received");
      g_last433MhzBathOff.setToEEPROM(now);
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Bath OFF received");
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    }
  }

  if (received==1381717) { // Bath on signal
    unknownReceived = false;
    if (now - g_last433MhzBathOn.getFromEEPROM() > SECS_PER_MIN) { // Accept only one signal per minute
      SERIALDEBUG.println("Bath ON received");
      g_last433MhzBathOn.setToEEPROM(now);
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Bath ON received");
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    }
  }

  if (received==14729269) { // Cafe on signal
    unknownReceived = false;
    if (now - g_last433MhzCafeOn.getFromEEPROM() > SECS_PER_MIN) { // Accept only one signal per minute
      SERIALDEBUG.println("Cafe ON received");
      g_last433MhzCafeOn.setToEEPROM(now);
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Cafe ON received");
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    }
  }
  if (received==14969669) { // Cafe off signal
    unknownReceived = false;
    if (now - g_last433MhzCafeOff.getFromEEPROM() > SECS_PER_MIN) { // Accept only one signal per minute
      SERIALDEBUG.println("Cafe OFF received");
      g_last433MhzCafeOff.setToEEPROM(now);
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Cafe OFF received");
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    }
  }

  if (received==15267436) { // WiFi on signal
    unknownReceived = false;
    if (now - g_last433MhzWiFiOn.getFromEEPROM() > SECS_PER_MIN) { // Accept only one signal per minute
      SERIALDEBUG.println("WiFi ON received");
      g_nextWifiOn = now + SECS_PER_MIN * 5; // Power on Wifi in 5 minutes to give access point enough time for booting
      g_last433MhzWiFiOn.setToEEPROM(now);

      ptrTimeinfo = localtime(&g_nextWifiOn);
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"WiFi start at %02d:%02d",ptrTimeinfo->tm_hour,ptrTimeinfo->tm_min);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    }
  }
  if (received==1316116) { // Test outlet
    msg.id=ID_INFO;
    time(&msg.timeStamp);
    snprintf(msg.strData,MAXMSGLENGTH+1,"Test outlet");
    xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    unknownReceived = false;
    // 1011482987, UTC 17.10.2024;18:00;0;37;363
    received = 0b00111100010010100000000101101011UL;
       /* Signal (32-bit):
       * 5 bit: Signature
       * 3 bit: ID
       * 1 bit: Low battery
       * 6 bit: Vcc (0-63)
       * 7 bit: unused
       * 10 bit: Runtime
       *
       */
  }

  if ((received & (0b11111 << 27)) == RCSIGNATURE) { // ASK or LoRa signal with my signature received
    unknownReceived = false;
    if (protocol == LORAPROTOCOL) SERIALDEBUG.println("LoRa received"); else SERIALDEBUG.println("433Mhz received");
    id = ((received >> 24) & 7);
    lowBattery = (received >> 23) & 1;

    // UTC time
    ptrTimeinfo = gmtime(&now);

    #define ID_STAIRS 1
    #define ID_WINDOW 3
    #define ID_SOLARPOWEREDSENDER 4
    #define ID_MAILBOX 5
    #define ID_WASHMACHINE 6
    #define ID_TEST 7

    switch (id) {
      case ID_STAIRS: // Stairs
      {
        /* Signal (32-bit):
         * 5 bit: Signature
         * 3 bit: ID
         * 1 bit: Low battery
         * 6 bit: Vcc (0-63)
         * 1 bit: unused
         * 7 bit: Humidity in % (127 marks invalid value)
         * 8 bit: Temperature in 0.5 degree steps with +40 degree shift to provide a range of -40 to +87 degree Celsius (87.5 marks an invalid value)
         * 1 bit: Odd parity
         */
        if (checkUnsignedLongOddParity(received)) { // Check parity
          if (now - g_pendingSensorData.sensor1LastDataTime > SECS_PER_MIN) { // Accept only one signal per minute
            SERIALDEBUG.println("Sensor 1 received");

            g_pendingSensorData.sensor1LowBattery = lowBattery;
            Blynk.virtualWrite(V2, g_pendingSensorData.sensor1LowBattery);
            if (g_pendingSensorData.sensor1LowBattery == 1) {
              if (sensor1LowBatteryThreshold > 0) { // Battery warning
                Blynk.logEvent("alert","LowBat Sensor Treppenhaus");
                sensor1LowBatteryThreshold --;
              }
            } else sensor1LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;

            receivedInt = (int) ((received >> 1) & 0b11111111) - 80;
            if (((received >> 1) & 0b111111) != 0b1111111) {
              g_pendingSensorData.sensor1Temperature = receivedInt*5;
              Blynk.virtualWrite(V0, g_pendingSensorData.sensor1Temperature/10.0f);
            }

            receivedInt = ((received >> 9) & 0b1111111);
            if (receivedInt != 0b1111111) {
              g_pendingSensorData.sensor1Humidity = receivedInt;
              Blynk.virtualWrite(V1, g_pendingSensorData.sensor1Humidity);
            }

            receivedInt = ((received >> 17) & 0b111111);
            if (receivedInt != 0b111111) g_pendingSensorData.sensor1Vcc = receivedInt;

            g_pendingSensorData.sensor1LastDataTime = now;

            snprintf(strData,MAXSTRDATALENGTH+1,"UTC %02d.%02d.%04d;%02d:%02d;%d;%.1f;%d;%d",
              ptrTimeinfo->tm_mday,
              ptrTimeinfo->tm_mon + 1,
              ptrTimeinfo->tm_year + 1900,
              ptrTimeinfo->tm_hour,
              ptrTimeinfo->tm_min,
              g_pendingSensorData.sensor1LowBattery,
              g_pendingSensorData.sensor1Temperature/10.0f,
              g_pendingSensorData.sensor1Humidity,
              g_pendingSensorData.sensor1Vcc
              );

            SERIALDEBUG.println(strData);
            msg.id=ID_INFO;
            time(&msg.timeStamp);
            snprintf(msg.strData,MAXMSGLENGTH+1,"Sensor 1 %i,%.1f,%i,%i",g_pendingSensorData.sensor1LowBattery,g_pendingSensorData.sensor1Temperature/10.0f,g_pendingSensorData.sensor1Humidity,g_pendingSensorData.sensor1Vcc);
            xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          } else SERIALDEBUG.println("Sensor 1 duplicate received");
        } else {
          SERIALDEBUG.println("Sensor 1 parity error");
        }
        break;
      }
      case ID_WINDOW: // Window
      {
        /* Signal (32-bit):
         * 5 bit: Signature
         * 3 bit: ID
         * 1 bit: Low battery
         * 6 bit: Vcc (0-63)
         * 1 Bit: Switch1
         * 1 Bit: Switch2
         * 7 bit: Humidity (127 marks invalid value)
         * 7 bit: Temperature with +40 degree shift to provide a range of -40 to +86 degree Celsius (87 marks an invalid value)
         * 1 bit: Odd parity
         */
        if (checkUnsignedLongOddParity(received)) { // Check parity
          if (now - g_pendingSensorData.sensor3LastDataTime > SECS_PER_MIN) { // Accept only one signal per minute
            SERIALDEBUG.println("Sensor 3 received");

            g_pendingSensorData.sensor3LowBattery = lowBattery;
            Blynk.virtualWrite(V9, g_pendingSensorData.sensor3LowBattery);
            if (g_pendingSensorData.sensor3LowBattery == 1) {
              if (sensor3LowBatteryThreshold > 0) { // Battery warning
                Blynk.logEvent("alert","LowBat Sensor Fenster");
                sensor3LowBatteryThreshold --;
              }
            } else sensor3LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;

            g_pendingSensorData.sensor3Switch1 = ((received >> 16) & 1);
            Blynk.virtualWrite(V7, g_pendingSensorData.sensor3Switch1);

            g_pendingSensorData.sensor3Switch2 = ((received >> 15) & 1);
            Blynk.virtualWrite(V8, g_pendingSensorData.sensor3Switch2);

            receivedInt = ((received >> 17) & 0b111111);
            if (receivedInt != 0b111111) g_pendingSensorData.sensor3Vcc = receivedInt;

            receivedInt = (int) ((received >> 1) & 0b1111111) - 40;
            if (((received >> 1) & 0b1111111) != 0b1111111) {
              g_pendingSensorData.sensor3Temperature = receivedInt*10;
              Blynk.virtualWrite(V13, g_pendingSensorData.sensor3Temperature/10.0f);
            }

            receivedInt = ((received >> 8) & 0b1111111);
            if (receivedInt != 0b1111111) {
              g_pendingSensorData.sensor3Humidity = receivedInt;
              Blynk.virtualWrite(V14, g_pendingSensorData.sensor3Humidity);
            }

            g_pendingSensorData.sensor3LastDataTime = now;

            snprintf(strData,MAXSTRDATALENGTH+1,"UTC %02d.%02d.%04d;%02d:%02d;%d;%d;%d;%.1f;%d;%d",
              ptrTimeinfo->tm_mday,
              ptrTimeinfo->tm_mon + 1,
              ptrTimeinfo->tm_year + 1900,
              ptrTimeinfo->tm_hour,
              ptrTimeinfo->tm_min,
              g_pendingSensorData.sensor3LowBattery,
              g_pendingSensorData.sensor3Switch1,
              g_pendingSensorData.sensor3Switch2,
              g_pendingSensorData.sensor3Temperature/10.0f,
              g_pendingSensorData.sensor3Humidity,
              g_pendingSensorData.sensor3Vcc
              );

            SERIALDEBUG.println(strData);
            msg.id=ID_INFO;
            time(&msg.timeStamp);
            snprintf(msg.strData,MAXMSGLENGTH+1,"Sensor 3 %i,%i,%i,%.1f,%i,%i",g_pendingSensorData.sensor3LowBattery,g_pendingSensorData.sensor3Switch1,g_pendingSensorData.sensor3Switch2,g_pendingSensorData.sensor3Temperature/10.0f,g_pendingSensorData.sensor3Humidity,g_pendingSensorData.sensor3Vcc);
            xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          } else SERIALDEBUG.println("Sensor 3 duplicate received");
        } else {
          SERIALDEBUG.println("Sensor 3 parity error");
        }
        break;
      }
      case ID_SOLARPOWEREDSENDER: // SolarPoweredSender
      {
        /* Signal (32-bit):
         * 5 bit: Signature
         * 3 bit: ID
         * 1 bit: Low battery
         * 6 bit: Vcc (0-63)
         * 7 bit: unused
         * 10 bit: Runtime
         */
        if (now - g_pendingSensorData.sensor4LastDataTime > 5*SECS_PER_MIN) { // Accept only one signal per five minutes
          SERIALDEBUG.println("Sensor 4 received");

          g_pendingSensorData.sensor4LowBattery = lowBattery;

          receivedInt = ((received >> 17) & 0b111111);
          if (receivedInt != 0b111111) g_pendingSensorData.sensor4Vcc = receivedInt;

          g_pendingSensorData.sensor4Runtime = (int) received & 1023;

          g_pendingSensorData.sensor4LastDataTime = now;
          snprintf(strData,MAXSTRDATALENGTH+1,"UTC %02d.%02d.%04d;%02d:%02d;%d;%d;%d",
            ptrTimeinfo->tm_mday,
            ptrTimeinfo->tm_mon + 1,
            ptrTimeinfo->tm_year + 1900,
            ptrTimeinfo->tm_hour,
            ptrTimeinfo->tm_min,
            g_pendingSensorData.sensor4LowBattery,
            g_pendingSensorData.sensor4Vcc,
            g_pendingSensorData.sensor4Runtime
            );

          SERIALDEBUG.println(strData);
          msg.id=ID_INFO;
          time(&msg.timeStamp);
          snprintf(msg.strData,MAXMSGLENGTH+1,"Sensor 4 %i,%i,%i",g_pendingSensorData.sensor4LowBattery,g_pendingSensorData.sensor4Vcc,g_pendingSensorData.sensor4Runtime);
          xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          sendToThingSpeak((float) (g_pendingSensorData.sensor4Vcc/10.0f),1);
        } else SERIALDEBUG.println("Sensor 4 duplicate received");
        break;
      }
      case ID_MAILBOX: // Mail box
      {
        /* Signal (32-bit):
         * 5 bit: Signature
         * 3 bit: ID
         * 1 bit: Low battery
         * 6 bit: Vcc (0-63)
         * 1 bit: Mail box sensor switch
         * 1 bit: Pin change interrupt (1 if signal was triggered by the mailbox slot; 0 if signal is the daily status signal)
         * 14 bit: unused
         * 1 bit: Odd parity
         */
        if (checkUnsignedLongOddParity(received)) { // Check parity
          if (now - g_pendingSensorData.sensor5LastDataTime > SECS_PER_MIN) { // Accept only one signal per minute
            SERIALDEBUG.println("Sensor 5 received");

            g_pendingSensorData.sensor5LowBattery = lowBattery;
            Blynk.virtualWrite(V12, g_pendingSensorData.sensor5LowBattery);
            if (g_pendingSensorData.sensor5LowBattery == 1) {
              if (sensor5LowBatteryThreshold > 0) { // Low battery warning
                Blynk.logEvent("alert","LowBat Sensor Briefkasten");
                sensor5LowBatteryThreshold --;
              }
            } else sensor5LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;

            receivedInt = ((received >> 17) & 0b111111);
            if (receivedInt != 0b111111) g_pendingSensorData.sensor5Vcc = receivedInt;

            g_pendingSensorData.sensor5Switch1 = ((received >> 16) & 1);
            g_pendingSensorData.sensor5PCI1 = ((received >> 15) & 1);
            if ((!g_mailAlert.getFromEEPROM()) && ((g_pendingSensorData.sensor5PCI1 == 1) ||
              (g_pendingSensorData.sensor5Switch1 == 1))) { // If alert is not already enabled => enable alert
              v_pendingBlynkMailAlert = alert; // WiFi is not always available => Send when connected
              g_mailAlert.setToEEPROM(true);
              msg.id = ID_BEEP;
              time(&msg.timeStamp);
              msg.strData[0]='\0';
              xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
              msg.id = ID_REFESHBUTTONS;
              time(&msg.timeStamp);
              msg.strData[0]='\0';
              xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
            }

            g_pendingSensorData.sensor5LastDataTime = now;

            snprintf(strData,MAXSTRDATALENGTH+1,"UTC %02d.%02d.%04d;%02d:%02d;%d;%d;%d;%d",
              ptrTimeinfo->tm_mday,
              ptrTimeinfo->tm_mon + 1,
              ptrTimeinfo->tm_year + 1900,
              ptrTimeinfo->tm_hour,
              ptrTimeinfo->tm_min,
              g_pendingSensorData.sensor5LowBattery,
              g_pendingSensorData.sensor5Switch1,
              g_pendingSensorData.sensor5PCI1,
              g_pendingSensorData.sensor5Vcc
              );

            SERIALDEBUG.println(strData);
            msg.id=ID_INFO;
            time(&msg.timeStamp);
            snprintf(msg.strData,MAXMSGLENGTH+1,"Sensor 5 %i,%i,%i,%i",g_pendingSensorData.sensor5LowBattery,g_pendingSensorData.sensor5Switch1,g_pendingSensorData.sensor5PCI1,g_pendingSensorData.sensor5Vcc);
            xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          } else SERIALDEBUG.println("Sensor 5 duplicate received");
        } else {
          SERIALDEBUG.println("Sensor 5 parity error");
        }
        break;
      }
      case ID_WASHMACHINE: // Wash machine
      {
        /* Signal (32-bit):
         * 5 bit: Signature
         * 3 bit: ID
         * 1 bit: Low battery
         * 6 bit: Vcc (0-63)
         * 8 bit: unused
         * 8 bit: type of message (0=STARTMESSAGE, 1=FINISHMESSAGE, 2=TESTMESSAGE)
         * 1 bit: Odd parity
         */
        if (checkUnsignedLongOddParity(received)) { // Check parity
          if (now - g_pendingSensorData.sensor6LastDataTime > 10) { // Accept only one signal ever 10 secs
            SERIALDEBUG.println("Sensor 6 received");
            g_pendingSensorData.sensor6LowBattery = lowBattery;
            if (g_pendingSensorData.sensor6LowBattery == 1) {
              if (sensor6LowBatteryThreshold > 0) { // Low battery warning
                Blynk.logEvent("alert","LowBat Sensor Waschmaschine");
                sensor6LowBatteryThreshold --;
              }
            } else sensor6LowBatteryThreshold = MAXLOWBATTERYNOTIFICATIONS;

            receivedInt = ((received >> 17) & 0b111111);
            if (receivedInt != 0b111111) g_pendingSensorData.sensor6Vcc = receivedInt;

            msg.id = ID_BEEP;
            time(&msg.timeStamp);
            msg.strData[0]='\0';
            xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

            strData[0] = '\0';
            byte type = (received>>1) & 255;
            switch (type) {
              case STARTMESSAGE:snprintf(strData,MAXSTRDATALENGTH+1,"Beginn der Wäsche... (Vcc=%.1fV)",g_pendingSensorData.sensor6Vcc/10.0f);break; // Wash maschine is started
              case ENDMESSAGE:snprintf(strData,MAXSTRDATALENGTH+1,"Wäsche ist fertig... (Vcc=%.1fV)",g_pendingSensorData.sensor6Vcc/10.0f);break; // Wash maschine is finished
              case TESTMESSAGE:snprintf(strData,MAXSTRDATALENGTH+1,"Testsignal Sensor6 (Vcc=%.1fV)",g_pendingSensorData.sensor6Vcc/10.0f);break;
            }
            if (strlen(strData) > 0) Blynk.logEvent("info",strData); // Send to Blynk
            g_pendingSensorData.sensor6LastDataTime = now;

            snprintf(strData,MAXSTRDATALENGTH+1,"UTC %02d.%02d.%04d;%02d:%02d;%d;%d",
              ptrTimeinfo->tm_mday,
              ptrTimeinfo->tm_mon + 1,
              ptrTimeinfo->tm_year + 1900,
              ptrTimeinfo->tm_hour,
              ptrTimeinfo->tm_min,
              g_pendingSensorData.sensor6LowBattery,
              g_pendingSensorData.sensor6Vcc
              );

            SERIALDEBUG.println(strData);
            msg.id=ID_INFO;
            time(&msg.timeStamp);
            snprintf(msg.strData,MAXMSGLENGTH+1,"Sensor 6 %i,%i,%i",g_pendingSensorData.sensor6LowBattery,g_pendingSensorData.sensor6Vcc,type);
            xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          } else SERIALDEBUG.println("Sensor 6 duplicate received");
        } else {
          SERIALDEBUG.println("Sensor 6 parity error");
        }
        break;
      }
      case ID_TEST: // Test sensor
      {
          receivedInt = ((received >> 17) & 0b111111);
          msg.id=ID_INFO;
          time(&msg.timeStamp);
          snprintf(msg.strData,MAXMSGLENGTH+1,"Test sensor");
          xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          msg.id=ID_BEEP;
          time(&msg.timeStamp);
          msg.strData[0] = '\0';
          xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
          break;
      }
    }
  }

  if (unknownReceived) { // Foreign signal
    if ((lastUnknownReceived == 0) || (lastUnknownReceived != received)) { // Spam filter
      msg.id=ID_INFO;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Received %lu,%u,%u",received,bitlength,protocol);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      lastUnknownReceived = received;
      duplicateWarned = false;
      SERIALDEBUG.println(msg.strData);
    } else {
      if (!duplicateWarned && (lastUnknownReceived == received)) {
        msg.id=ID_INFO;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"Suppressing duplicates...");
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
        duplicateWarned = true;
        SERIALDEBUG.println("Suppressing duplicates...");
      }
    }
  } else lastUnknownReceived = 0;
}

// Check for ASK 433Mhz receiver signals
void checkForASKSignals() {
  unsigned long received;
  unsigned int bitlength;
  unsigned int protocol;
  // Process 433Mhz receiver signals
  while (g_433MHzRCSwitch.available()) {
    received = g_433MHzRCSwitch.getReceivedValue();
    bitlength = g_433MHzRCSwitch.getReceivedBitlength();
    protocol = g_433MHzRCSwitch.getReceivedProtocol();
    g_433MHzRCSwitch.resetAvailable();
    checkSignal(received,bitlength,protocol);
  }
}

// Check for LoRa signals
void checkForLoRaSignals() {
  #define MAXSTRDATALENGTH 10
  char strData[MAXSTRDATALENGTH+1];
  DisplayMessage msg;

  unsigned long received;
  char* strPtr;

  if (xSemaphoreTake( g_semaphoreSPIBus, 10000 / portTICK_PERIOD_MS) == pdTRUE) { // Take SPI semaphore to prevent problems with the TFT

    int packetSize = LoRa.parsePacket();
    if (packetSize) {
      cli();
      v_LoRaReceived = 0;
      sei();

      int strPosition = 0;
      while (LoRa.available() && (strPosition < MAXSTRDATALENGTH)) {
        strData[strPosition] = (char)LoRa.read();
        strPosition++;
      }
      strData[strPosition] = '\0'; // Terminate string
      received = strtoul (strData,&strPtr,10);
      if ((strPtr != strData) && ((received & (0b11111 << 27)) == RCSIGNATURE)) {
        // Send XOR response back to sender
        LoRa.beginPacket();
        LoRa.print(0xfffffffful^received);
        LoRa.endPacket();
        LoRa.receive(); // Reenable RX_CONTINUOUS
      }
      xSemaphoreGive( g_semaphoreSPIBus );
      if (strPtr == strData) {
        msg.id = ID_INFO;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"LoRa NaN %s",strData);
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      } else {
        checkSignal(received,32,LORAPROTOCOL);
      }
    } else xSemaphoreGive( g_semaphoreSPIBus );
  } else {
    SERIALDEBUG.println("Error: SPI Semaphore Timeout");
    beep();
    beep();
    beep();
  }
}

// Create fake data in demo mode
void processDemoMode() {
  static int demoCounter = 0;
  static unsigned long lastDemoMS = 0;
  DisplayMessage msg;
  sensorData newSensorData, emptySensorData;
  time_t now;

  time(&now);
  now = (now / SECS_PER_HOUR) * SECS_PER_HOUR;
  if (v_demoModeEnabled && (millis() - lastDemoMS > 2000)) { // Only in demo mode and every 2 seconds
    // create "fake data"
    demoCounter++;
    g_pendingSensorData.sensor1LowBattery = random(0,2);
    g_pendingSensorData.sensor1Temperature = random(100,300);
    g_pendingSensorData.sensor1Humidity = random(0,100);
    g_pendingSensorData.sensor3LowBattery = random(0,2);
    g_pendingSensorData.sensor3Switch1 = random(0,2);
    g_pendingSensorData.sensor3Switch2 = random(0,2);
    g_pendingSensorData.sensor3Temperature = sin((2*PI/360.0f)*((demoCounter *20) % 360) )*200.0f;
    g_pendingSensorData.sensor3Humidity = random(30,70);
    g_pendingSensorData.sensor5LowBattery = random(0,2);

    newSensorData = g_pendingSensorData;
    newSensorData.time = now;

    // Send "fake data" to display
    xQueueSend( g_displayDatQueue, ( void * ) &newSensorData, portMAX_DELAY );

    // Reset pending sensor data
    g_pendingSensorData = emptySensorData;

    lastDemoMS = millis();
  }
}

// Get temperature, humidity and pressure from BME sensor
void readBME280() {
  DisplayMessage msg;
  int receivedInt;
  float receivedFloat;
  time_t now;
  static unsigned long lastBME280ReceivedMS = -SECS_PER_MIN * 1000;

  // Read BME280 once per minute (in demo mode every second)
  if (((millis() - lastBME280ReceivedMS > SECS_PER_MIN * 1000) && v_BME280ready && g_timeSet)||
    ((millis() - lastBME280ReceivedMS >= 1000) && v_demoModeEnabled)){
    time(&now);

    receivedFloat = g_BME280.readTemperature();
    if (isnan(receivedFloat)) {
      SERIALDEBUG.print("Error: temp. data from BME280 NAN");

      msg.id=ID_ALERT;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"BME-temp. NAN");
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    } else {

      receivedInt = (int) round((receivedFloat)*10);
      if ((receivedInt >= -40*10) && (receivedInt <=85*10)) {
        g_pendingSensorData.sensor2Temperature = receivedInt;
        g_pendingSensorData.sensor2LastDataTime = now;
      } else {
        SERIALDEBUG.print("Error: Invalid temp. data from BME280 ");
        SERIALDEBUG.println(receivedInt);

        msg.id=ID_ALERT;
        time(&msg.timeStamp);
        snprintf(msg.strData,MAXMSGLENGTH+1,"Invalid BME-temp. %.1f",receivedFloat);
        xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
      }
    }

    receivedInt =  (int) round(g_BME280.readHumidity());
    if ((receivedInt > 0) && (receivedInt <=100)) {
      g_pendingSensorData.sensor2Humidity = receivedInt;
      g_pendingSensorData.sensor2LastDataTime = now;
    } else {
      SERIALDEBUG.print("Error: Invalid humidity data from BME280 ");
      SERIALDEBUG.println(receivedInt);

      msg.id=ID_ALERT;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Invalid BME-hum. %d",receivedInt);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );

    }
    // Pressure for sea level based on my location
    receivedInt = (int) round (g_BME280.seaLevelForAltitude(440,g_BME280.readPressure() / 100.0F));
    if ((receivedInt >= 300) && (receivedInt <=1100)) {
      g_pendingSensorData.sensor2Pressure = receivedInt;
      g_pendingSensorData.sensor2LastDataTime = now;
    } else {
      SERIALDEBUG.print("Error: Invalid pressure data from BME280 ");
      SERIALDEBUG.println(receivedInt);

      msg.id=ID_ALERT;
      time(&msg.timeStamp);
      snprintf(msg.strData,MAXMSGLENGTH+1,"Invalid BME-press. %d",receivedInt);
      xQueueSend( g_displayMsgQueue, ( void * ) &msg, portMAX_DELAY );
    }
    lastBME280ReceivedMS = millis();
  }
}
