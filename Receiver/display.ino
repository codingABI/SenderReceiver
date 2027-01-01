/* ----------- Stuff for the tft display ----------
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 */

/*
 * Definitions for scrolling area at the lower end of the screen
 * The scrolling area must be a integral multiple of TEXT_HEIGHT
 */
#define TOP_FIXED_AREA 272 // Linenumbers of the non scrolling area on top of screen
#define TEXT_HEIGHT 8 // Height of a text line in scrolled area

#define COLORFONT TFT_WHITE // Color for text
#define COLORFONTDIMMED TFT_DARKGREY // Color for dimmed text
#define COLORBACKGROUND TFT_BLACK // Default background color

#define QRCODE_MODULESIZE 6 // Size of a QR code module in pixels

// Base class to display a value
class displayValue {
  public:
    displayValue(word x, word y):m_x(x), m_y(y) {
      resetDrawn();
    }
    void resetDrawn() {
      m_bValueDrawn = false;
    }
  protected:
    word m_x;
    word m_y;
    bool m_bValueDrawn;
};

// Base class to display a value, min and max
class displayValueMinMax : public displayValue {
  public:
    displayValueMinMax(word x, word y):displayValue(x,y) {
      resetDrawn();
    }
    void resetDrawn() {
      displayValue::resetDrawn();
      m_bMinDrawn = false;
      m_bMaxDrawn = false;
    }
  protected:
    bool m_bMinDrawn;
    bool m_bMaxDrawn;
};

// Class to display a temperature value
class displayTemperature : public displayValueMinMax {
  public:
    displayTemperature(word x, word y,  int* pValue, int* pMin, int* pMax) : displayValueMinMax(x,y) {
      configASSERT(pValue != NULL);
      configASSERT(pMin != NULL);
      configASSERT(pMax != NULL);
      m_pValue = pValue;
      m_pMin = pMin;
      m_pMax = pMax;
      m_previousValidDisplayValue = NOVALIDTEMPERATUREDATA;
    }
    void drawUnit() { // Draw unit
      g_tft.drawString("`C",m_x+3,m_y+6,2);
    }
    void drawValue() { // Draw text for value/min/max
      #define MAXSTRDATALENGTH 40
      char strData[MAXSTRDATALENGTH+1] = "";

      // Current value
      int displayValue = (int)round(*m_pValue/10.0f);
      if ((displayValue != m_lastDisplayValue) || (!m_bValueDrawn)) {
        g_tft.setTextDatum(MR_DATUM);
        g_tft.setTextPadding( g_tft.textWidth("+88", 4) );
        if (*m_pValue != NOVALIDTEMPERATUREDATA) {
          snprintf(strData,MAXSTRDATALENGTH+1,"%d",displayValue);
          m_previousValidDisplayValue = displayValue;
        } else {
          if (m_previousValidDisplayValue != NOVALIDTEMPERATUREDATA) {
            snprintf(strData,MAXSTRDATALENGTH+1,"%d",m_previousValidDisplayValue);
            g_tft.setTextColor(COLORFONTDIMMED,COLORBACKGROUND);
          } else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        }
        g_tft.drawString(strData,m_x,m_y, 4);
        m_lastDisplayValue = displayValue;
        m_bValueDrawn = true;
      }

      g_tft.setTextDatum(ML_DATUM);
      g_tft.setTextColor(COLORFONT,COLORBACKGROUND);

      // Max value
      if ((*m_pValue != NOVALIDTEMPERATUREDATA) && (
        (*m_pValue > *m_pMax)
        || (*m_pMax == NOVALIDTEMPERATUREDATA)))
        *m_pMax = *m_pValue;
      int displayMax = (int)round(*m_pMax/10.0f);
      if ((displayMax != m_lastDisplayMax) || (!m_bMaxDrawn)) {
        g_tft.setTextPadding( g_tft.textWidth("+88", 1) );
        if (*m_pMax != NOVALIDTEMPERATUREDATA) snprintf(strData,MAXSTRDATALENGTH+1,"%d",displayMax); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        g_tft.drawString(strData,m_x+3,m_y-12,1);
        m_lastDisplayMax = displayMax;
        m_bMaxDrawn = true;
      }

      // Min value
      if ((*m_pValue != NOVALIDTEMPERATUREDATA) && (
        (*m_pValue < *m_pMin)
        || (*m_pMin == NOVALIDTEMPERATUREDATA)))
        *m_pMin = *m_pValue;
      int displayMin = (int)round(*m_pMin/10.0f);
      if ((displayMin != m_lastDisplayMin) || (!m_bMinDrawn)) {
        g_tft.setTextPadding( g_tft.textWidth("+88", 1) );
        if (*m_pMin != NOVALIDTEMPERATUREDATA) snprintf(strData,MAXSTRDATALENGTH+1,"%d",displayMin); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        g_tft.drawString(strData,m_x+3,m_y-4,1);
        m_lastDisplayMin = displayMin;
        m_bMinDrawn = true;
      }
    }
  private:
    int m_lastDisplayValue;
    int m_lastDisplayMin;
    int m_lastDisplayMax;
    int m_previousValidDisplayValue;
    int *m_pValue;
    int *m_pMin;
    int *m_pMax;
};

// Class to display a humidity value
class displayHumidity : public displayValueMinMax {
  public:
    displayHumidity(word x, word y, byte* pValue, byte* pMin, byte* pMax) : displayValueMinMax(x,y) {
      configASSERT(pValue != NULL);
      configASSERT(pMin != NULL);
      configASSERT(pMax != NULL);
      m_pValue = pValue;
      m_pMin = pMin;
      m_pMax = pMax;
      m_previousValidValue = NOVALIDHUMIDITYDATA;
    }
    void drawUnit() { // Draw unit
      g_tft.drawString("%",m_x+3,m_y+6,2);
    }
    void drawValue() { // Draw text for value/min/max
      #define MAXSTRDATALENGTH 40
      char strData[MAXSTRDATALENGTH+1] = "";

      // Current value
      if ((*m_pValue != m_lastValue) || (!m_bValueDrawn)) {
        g_tft.setTextDatum(MR_DATUM);
        g_tft.setTextPadding( g_tft.textWidth("188", 4) );
        if (*m_pValue != NOVALIDHUMIDITYDATA) {
          snprintf(strData,MAXSTRDATALENGTH+1,"%d",*m_pValue);
          m_previousValidValue = *m_pValue;
        } else {
          if (m_previousValidValue != NOVALIDHUMIDITYDATA) {
            snprintf(strData,MAXSTRDATALENGTH+1,"%d",m_previousValidValue);
            g_tft.setTextColor(COLORFONTDIMMED,COLORBACKGROUND);
          } else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        }
        g_tft.drawString(strData,m_x,m_y, 4);
        m_lastValue = *m_pValue;
        m_bValueDrawn;
      }

      g_tft.setTextDatum(ML_DATUM);
      g_tft.setTextColor(COLORFONT,COLORBACKGROUND);

      // Max value
      if ((*m_pValue != NOVALIDHUMIDITYDATA) && (
        (*m_pValue > *m_pMax)
        || (*m_pMax == NOVALIDHUMIDITYDATA)))
        *m_pMax = *m_pValue;
      if ((*m_pMax != m_lastMax) || (!m_bMaxDrawn)) {
       g_tft.setTextPadding( g_tft.textWidth("188", 1) );
        if (*m_pMax != NOVALIDHUMIDITYDATA) snprintf(strData,MAXSTRDATALENGTH+1,"%d",*m_pMax); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        g_tft.drawString(strData,m_x+3,m_y-12,1);
        m_lastMax = *m_pMax;
        m_bMaxDrawn = true;
      }

      // Min value
      if ((*m_pValue != NOVALIDHUMIDITYDATA) && (
        (*m_pValue < *m_pMin)
        || (*m_pMin == NOVALIDHUMIDITYDATA)))
        *m_pMin = *m_pValue;
      if ((*m_pMin != m_lastMin) || (!m_bMinDrawn)) {
        g_tft.setTextPadding( g_tft.textWidth("188", 1) );
        if (*m_pMin != NOVALIDHUMIDITYDATA) snprintf(strData,MAXSTRDATALENGTH+1,"%d",*m_pMin); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        g_tft.drawString(strData,m_x+3,m_y-4,1);
        m_lastMin = *m_pMin;
        m_bMinDrawn = true;
      }
    }
  private:
    byte m_lastValue;
    byte m_lastMin;
    byte m_lastMax;
    byte m_previousValidValue;
    byte *m_pValue;
    byte *m_pMin;
    byte *m_pMax;
};

// Class to display a pressure value
class displayPressure : public displayValueMinMax {
  public:
    displayPressure(word x, word y, int* pValue, int* pMin, int* pMax) : displayValueMinMax(x,y) {
      configASSERT(pValue != NULL);
      configASSERT(pMin != NULL);
      configASSERT(pMax != NULL);
      m_pValue = pValue;
      m_pMin = pMin;
      m_pMax = pMax;
      m_previousValidValue = NOVALIDPRESSUREDATA;
    }
    void drawUnit() { // Draw unit
      g_tft.drawString("hPa",m_x+3,m_y+6,2);
    }
    void drawValue() { // Draw text for value/min/max
      #define MAXSTRDATALENGTH 40
      char strData[MAXSTRDATALENGTH+1] = "";

      // Current value
      if ((*m_pValue != m_lastValue) || (!m_bValueDrawn)) {
        g_tft.setTextDatum(MR_DATUM);
        g_tft.setTextPadding( g_tft.textWidth("1888", 4) );
        if (*m_pValue != NOVALIDPRESSUREDATA) {
          snprintf(strData,MAXSTRDATALENGTH+1,"%d",*m_pValue);
          m_previousValidValue = *m_pValue;
        } else {
          if (m_previousValidValue != NOVALIDPRESSUREDATA) {
            snprintf(strData,MAXSTRDATALENGTH+1,"%d",m_previousValidValue);
            g_tft.setTextColor(COLORFONTDIMMED,COLORBACKGROUND);
          } else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        }
        g_tft.drawString(strData,m_x,m_y, 4);
        m_lastValue = *m_pValue;
        m_bValueDrawn = true;
      }

      g_tft.setTextDatum(ML_DATUM);
      g_tft.setTextColor(COLORFONT,COLORBACKGROUND);

      // Max value
      if ((*m_pValue != NOVALIDPRESSUREDATA) && (
        (*m_pValue > *m_pMax)
        || (*m_pMax == NOVALIDPRESSUREDATA)))
        *m_pMax = *m_pValue;
      if ((*m_pMax != m_lastMax) || (!m_bMaxDrawn)) {
        g_tft.setTextPadding( g_tft.textWidth("1888", 1) );
        if (*m_pMax != NOVALIDPRESSUREDATA) snprintf(strData,MAXSTRDATALENGTH+1,"%d",*m_pMax); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        g_tft.drawString(strData,m_x+3,m_y-12,1);
        m_lastMax = *m_pMax;
        m_bMaxDrawn = true;
      }

      // Min value
      if ((*m_pValue != NOVALIDPRESSUREDATA) && (
        (*m_pValue < *m_pMin)
        || (*m_pMin == NOVALIDPRESSUREDATA)))
        *m_pMin = *m_pValue;
      if ((*m_pMin != m_lastMin) || (!m_bMinDrawn)) {
        g_tft.setTextPadding( g_tft.textWidth("1888", 1) );
        if (*m_pMin != NOVALIDPRESSUREDATA) snprintf(strData,MAXSTRDATALENGTH+1,"%d",*m_pMin); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
        g_tft.drawString(strData,m_x+3,m_y-4,1);
        m_lastMin = *m_pMin;
        m_bMinDrawn = true;
      }
    }
  private:
    int m_lastValue;
    int m_lastMin;
    int m_lastMax;
    int m_previousValidValue;
    int *m_pValue;
    int *m_pMin;
    int *m_pMax;
};

// Class to display window sensors
class displayWindowSensors : public displayValue {
  public:
    displayWindowSensors(word x, word y, byte* pSwitch1, byte* pSwitch2) : displayValue(x,y) {
      configASSERT(pSwitch1 != NULL);
      configASSERT(pSwitch2 != NULL);
      m_pSwitch1 = pSwitch1;
      m_pSwitch2 = pSwitch2;
    }
    void draw() { // Draw window symbol for sensor values
      #define CROSSWIDTH 19
      #define CROSSHEIGHT 27

      if ((m_lastSwitch1 != *m_pSwitch1)
        || (m_lastSwitch2 != *m_pSwitch2)
        || (!m_bValueDrawn)) {
        if ((*m_pSwitch1 == NOVALIDSWITCHDATA)
          || (*m_pSwitch2 == NOVALIDSWITCHDATA)) { // Unknown
          g_tft.drawLine(m_x+CROSSWIDTH/2,m_y,m_x+CROSSWIDTH/2,m_y+CROSSHEIGHT-1,TFT_DARKGREY);
          g_tft.drawLine(m_x,m_y+CROSSHEIGHT/2,m_x+CROSSWIDTH-1,m_y+CROSSHEIGHT/2,TFT_DARKGREY);
        } else {
          if (*m_pSwitch2 == 1) { // Open
              g_tft.drawLine(m_x+CROSSWIDTH/2,m_y,m_x+CROSSWIDTH/2,m_y+CROSSHEIGHT-1,TFT_BLACK);
              g_tft.drawLine(m_x,m_y+CROSSHEIGHT/2,m_x+CROSSWIDTH-1,m_y+CROSSHEIGHT/2,TFT_BLACK);
          } else {
            if (*m_pSwitch1 == 1) { // Tilted
              g_tft.drawLine(m_x+CROSSWIDTH/2,m_y,m_x+CROSSWIDTH/2,m_y+CROSSHEIGHT/2-1,TFT_BLACK);
              g_tft.drawLine(m_x+CROSSWIDTH/2,m_y+CROSSHEIGHT/2,m_x+CROSSWIDTH/2,m_y+CROSSHEIGHT-1,TFT_WHITE);
              g_tft.drawLine(m_x,m_y+CROSSHEIGHT/2,m_x+CROSSWIDTH-1,m_y+CROSSHEIGHT/2,TFT_WHITE);
            } else { // Closed
              g_tft.drawLine(m_x+CROSSWIDTH/2,m_y,m_x+CROSSWIDTH/2,m_y+CROSSHEIGHT-1,TFT_WHITE);
              g_tft.drawLine(m_x,m_y+CROSSHEIGHT/2,m_x+CROSSWIDTH-1,m_y+CROSSHEIGHT/2,TFT_WHITE);
            }
          }
        }
        m_lastSwitch1 = *m_pSwitch1;
        m_lastSwitch2 = *m_pSwitch2;
        m_bValueDrawn = true;
      }
    }
  private:
    byte m_lastSwitch1;
    byte m_lastSwitch2;
    byte *m_pSwitch1;
    byte *m_pSwitch2;
};

// Class to display a battery status
class displayBatteryState : public displayValue {
  public:
    displayBatteryState(word x, word y, byte* pLowBattery) : displayValue(x,y) {
      configASSERT(pLowBattery != NULL);
      m_pLowBattery = pLowBattery;
    }
    void draw() { // Draw battery status symbols
      if ((m_lastLowBattery != *m_pLowBattery)
        || (!m_bValueDrawn)) {

        uint16_t color;
        #define BATWIDTH 6
        #define BATHEIGHT 10
        color = COLORBACKGROUND;
        switch(*m_pLowBattery) {
          case 0: color=TFT_GREEN;break;
          case 1: color=TFT_RED;break;
        }
        // Draw red or green (black only at reset/startup)
        if ((color != COLORBACKGROUND) || !m_bValueDrawn) g_tft.fillRect(m_x,m_y,BATWIDTH,BATHEIGHT,color);
        if (color != COLORBACKGROUND) m_lastLowBattery = *m_pLowBattery;
        m_bValueDrawn = true;
      }
    }
  private:
    byte m_lastLowBattery;
    byte *m_pLowBattery;
};

// Class to display a switch button
class displaySwitch : public displayValue {
  public:
    displaySwitch(word x, word y) : displayValue(x,y) {}
    void draw(bool switchState) { // Draw switch button
      if ((m_lastSwitch != switchState)
        || (!m_bValueDrawn)) {

        #define DOTSIZE 7
        #define DOTDISTANCE 15 // 14 is a little bit too small for DOTSIZE 7

        if (switchState) {
          g_tft.fillCircle(m_x, m_y, DOTSIZE, COLORFONT);
          g_tft.fillCircle(m_x + DOTDISTANCE, m_y, DOTSIZE, COLORBACKGROUND);
        } else {
          g_tft.fillCircle(m_x, m_y, DOTSIZE, COLORBACKGROUND);
          g_tft.fillCircle(m_x + DOTDISTANCE, m_y, DOTSIZE, TFT_DARKGREY);
        }
        m_lastSwitch = switchState;
        m_bValueDrawn = true;
      }
    }
  private:
    bool m_lastSwitch;
};

// Class to display a mail alert symbol
class displayMailSwitch : public displayValue {
  public:
    displayMailSwitch(word x, word y) : displayValue(x,y) {}
    void draw(bool switchState) { // Draw mail alert symbol
      if ((m_lastSwitch != switchState)
        || (!m_bValueDrawn)) {

        // Mail alert symbol
        #define SYMBOLSIZE 20 // width = SYMBOLSIZE*2, height = SYMBOLSIZE
        word x = m_x+80/2-SYMBOLSIZE;
        word y = m_y+(32-SYMBOLSIZE)/2;
        if (switchState) {
          g_tft.fillRect(x,y,SYMBOLSIZE*2,SYMBOLSIZE,TFT_RED);
          g_tft.drawRect(x,y,SYMBOLSIZE*2,SYMBOLSIZE,TFT_WHITE);
          g_tft.drawLine(x,y,x+SYMBOLSIZE-1,y+SYMBOLSIZE/2,TFT_WHITE);
          g_tft.drawLine(x+SYMBOLSIZE,y+SYMBOLSIZE/2,x+SYMBOLSIZE*2-1,y,TFT_WHITE);
        } else g_tft.fillRect(x,y,SYMBOLSIZE*2,SYMBOLSIZE,COLORBACKGROUND);
        m_lastSwitch = switchState;
        m_bValueDrawn = true;
      }
    }
  private:
    bool m_lastSwitch;
};

// Function called for displaying the QR code after encoding is complete
void drawQrcode(esp_qrcode_handle_t qrcode) {

  int qrSize = esp_qrcode_get_size(qrcode);

  #define AREAHEIGHT 200 // Y=200 is begin of the button area
  g_tft.fillRect(0,0,g_tft.width(),AREAHEIGHT,COLORBACKGROUND);
  // Version 5 QR-Code 37x37 (45x45 with quiet zone)
  byte x_offset = (g_tft.width() - qrSize*QRCODE_MODULESIZE)/2;
  byte y_offset = (AREAHEIGHT - qrSize*QRCODE_MODULESIZE)/2;
  for (byte y = 0; y < qrSize; y++) {
    // Each horizontal module
    for (byte x = 0; x < qrSize; x++) {
      if (esp_qrcode_get_module(qrcode, x, y))
        g_tft.fillRect(x_offset+x*QRCODE_MODULESIZE,y_offset+y*QRCODE_MODULESIZE,QRCODE_MODULESIZE,QRCODE_MODULESIZE,COLORFONT);
    }
  }
}

// Task for tft display
void taskDisplay(void * parameter) {
  DisplayMessage msg;
  sensorData datasetCurrent, datasetMax, datasetMin;
  #define SPRITEY 160
  #define MAXSTRDATALENGTH 79
  char strData[MAXSTRDATALENGTH+1];
  #define GRAPHDATAOFFSET 127 // Offset to support negative data values
  #define GRAPHDATAUNITFORMAT " %d`C"
  #define GRAPHDATANODATA 255
  byte graphData[GRAPHDATAMAXITEMS];
  byte graphHour[GRAPHDATAMAXITEMS];
  byte graphLastPos, graphNextPos, graphIterationPos;

  bool touchWaitingRelease = true;
  bool restoreDefaultDisplayPending = false;
  unsigned long lastScreensaverMS=0;
  unsigned long lastTouchMS = 0;
  unsigned long lastTime = 0;
  uint16_t x, y, touchX, touchY;
  uint16_t yDraw = 0;
  time_t now;
  bool initialDisplay = true;
  struct tm * ptrTimeinfo;
  TFT_eSprite graphSprite = TFT_eSprite(&g_tft);
  bool lastDemoModeEnabled = false;
  bool qrcodePending = false;

  // Values, switches and symbols to display
  x = g_tft.width()/2-10;
  y = 16;
  displayTemperature sensor1Temperature(x,y,
    &(datasetCurrent.sensor1Temperature),
    &(datasetMin.sensor1Temperature),
    &(datasetMax.sensor1Temperature));
  displayTemperature sensor3Temperature(x,y+=32,
    &(datasetCurrent.sensor3Temperature),
    &(datasetMin.sensor3Temperature),
    &(datasetMax.sensor3Temperature));
  displayTemperature sensor2Temperature(x,y+=32,
    &(datasetCurrent.sensor2Temperature),
    &(datasetMin.sensor2Temperature),
    &(datasetMax.sensor2Temperature));
  x = g_tft.width()/2+75;
  y = 16;
  displayHumidity sensor1Humidity(x,y,
    &(datasetCurrent.sensor1Humidity),
    &(datasetMin.sensor1Humidity),
    &(datasetMax.sensor1Humidity));
  displayHumidity sensor3Humidity(x,y+=32,
    &(datasetCurrent.sensor3Humidity),
    &(datasetMin.sensor3Humidity),
    &(datasetMax.sensor3Humidity));
  displayHumidity sensor2Humidity(x,y+=32,
    &(datasetCurrent.sensor2Humidity),
    &(datasetMin.sensor2Humidity),
    &(datasetMax.sensor2Humidity));
  x = g_tft.width()/2+65;
  y = 112;
  displayPressure sensor2Pressure(x,y,
    &(datasetCurrent.sensor2Pressure),
    &(datasetMin.sensor2Pressure),
    &(datasetMax.sensor2Pressure));
  x = 37-8-2-2;
  y = 112-64-8-8+1;
  displayWindowSensors sensor3Switches(x,y,
    &(datasetCurrent.sensor3Switch1),
    &(datasetCurrent.sensor3Switch2));
  x = 1;
  y = 2;
  displayBatteryState sensor1LowBattery(x,y,&(datasetCurrent.sensor1LowBattery));
  displayBatteryState sensor3LowBattery(x,y+=32,&(datasetCurrent.sensor3LowBattery));
  displayBatteryState sensor5LowBattery(x,y+=32+32,&(datasetCurrent.sensor5LowBattery));
  x = 53;
  y = 215;
  displaySwitch switchScreenSaverEnabled(x,y);
  displaySwitch switchSoundDisabled(x+80,y);
  displaySwitch switchPIREnabled(x+80+80,y);
  displaySwitch switchWiFiEnabled(x,y+32);
  displaySwitch switchDemoModeEnabled(x+80,y+32);
  displayMailSwitch switchMailAlert(160,232);

  SERIALDEBUG.print("taskDisplay, CPU:");
  SERIALDEBUG.print(xPortGetCoreID());
  SERIALDEBUG.print(", Prio:");
  SERIALDEBUG.print(uxTaskPriorityGet(NULL));
  SERIALDEBUG.print(", MinStackFreeBytes:");
  SERIALDEBUG.print(uxTaskGetStackHighWaterMark(NULL));
  SERIALDEBUG.println();

  // Reset graph and load graph from EEPROM
  for (int i=0;i<GRAPHDATAMAXITEMS;i++) { graphData[i]=GRAPHDATANODATA; graphHour[i]=GRAPHDATANODATA; };
  graphLastPos=0;
  g_graph.getFromEEPROM(graphData,graphHour,graphLastPos);

  graphSprite.setColorDepth(16);
  graphSprite.createSprite(240, 40);

  // Screen init
  if (xSemaphoreTake( g_semaphoreSPIBus, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
    g_tft.setRotation(0); // Need 0 for hardware scrolling
    g_tft.fillRect(0,TOP_FIXED_AREA,g_tft.width(),g_tft.height()-TOP_FIXED_AREA,TFT_BLACK);
    drawBmp("/gui01.bmp", 0, 0);

    switchScreenSaverEnabled.draw(v_switchScreenSaverEnabled);
    switchSoundDisabled.draw(v_switchSoundDisabled);
    switchPIREnabled.draw(v_switchPIREnabled);
    switchWiFiEnabled.draw(v_switchWiFiEnabled);
    switchDemoModeEnabled.draw(v_switchDemoModeEnabled);
    switchMailAlert.draw(g_mailAlert.getFromEEPROM());

    // Draw units
    g_tft.setTextDatum(ML_DATUM);
    sensor1Temperature.drawUnit();
    sensor3Temperature.drawUnit();
    sensor2Temperature.drawUnit();
    sensor1Humidity.drawUnit();
    sensor3Humidity.drawUnit();
    sensor2Humidity.drawUnit();
    sensor2Pressure.drawUnit();

    setupScrollArea(TOP_FIXED_AREA,0);

    xSemaphoreGive( g_semaphoreSPIBus );
  } else {
    SERIALDEBUG.println("Error: SPI Semaphore Timeout");
    beep();
    beep();
    beep();
  }

  lastDemoModeEnabled = v_demoModeEnabled;
  for (;;) {
    if (xSemaphoreTake( g_semaphoreSPIBus, 10000 / portTICK_PERIOD_MS) == pdTRUE) {
      cli();
      if ((v_detectedPIR) && (v_switchPIREnabled)) {
        lastScreensaverMS = millis();
        v_detectedPIR = false;
      }
      sei();
          
      while( xQueueReceive( g_displayMsgQueue,&msg , 0 ) == pdPASS ) { // Process complete message queue
        if ((msg.id == ID_INFO) || (msg.id == ID_ALERT)) {
          if (xSemaphoreTake( g_semaphoreLittleFS, 1000 / portTICK_PERIOD_MS) == pdTRUE) {
            // Log message to logfile
            fs::File file = LittleFS.open(LOGFILE, "r");
            if (file) {
              // Create backup of logfile when logfile is too big and delete previous backup
              if (file.size() > MAXLOGFILESIZE) {
                file.close();
                LittleFS.remove(BACKUPLOGFILE);
                LittleFS.rename(LOGFILE,BACKUPLOGFILE);
              } else file.close();
            }
            xSemaphoreGive( g_semaphoreLittleFS );
          } else {
            SERIALDEBUG.println("Error: LittleFS Semaphore Timeout");
            beep();
            beep(SHORTBEEP);
            beep();
          }
          struct timeval tv;
          gettimeofday(&tv, NULL); // Use gettimeofday to get usecs
          ptrTimeinfo = gmtime ( &tv.tv_sec );
          snprintf(strData,MAXSTRDATALENGTH+1,"%04d-%02d-%02dT%02d:%02d:%02d.%03dZ;%s;%s",ptrTimeinfo->tm_year + 1900,ptrTimeinfo->tm_mon + 1,ptrTimeinfo->tm_mday,ptrTimeinfo->tm_hour,ptrTimeinfo->tm_min,ptrTimeinfo->tm_sec,((tv.tv_usec / 1000) % 1000),(msg.id == ID_ALERT)?"ERR":"INF",msg.strData);
          appendToFile(LOGFILE,strData,"UTC-Time;Type;Message");

          ptrTimeinfo = localtime ( &msg.timeStamp );
          snprintf(strData,MAXSTRDATALENGTH+1,"%02d:%02d:%02d %s",ptrTimeinfo->tm_hour,ptrTimeinfo->tm_min,ptrTimeinfo->tm_sec,msg.strData);

          #define MAXSCREENCHARS 40
          if (strlen(strData) > MAXSCREENCHARS) {
            strData[MAXSCREENCHARS]='\0';
            strData[MAXSCREENCHARS-1]='.';
            strData[MAXSCREENCHARS-2]='.';
          }
          g_tft.setTextDatum(TL_DATUM);
          yDraw = scroll_line(g_tft.textWidth(strData,1));
          if (yDraw % (TEXT_HEIGHT*2) == 0) {
            if (msg.id == ID_ALERT) {
              g_tft.setTextColor(TFT_RED,TFT_BLACK);
              beep(LONGBEEP);
            } else g_tft.setTextColor(TFT_WHITE,TFT_BLACK);
          } else {
            if (msg.id == ID_ALERT) g_tft.setTextColor(TFT_RED,TFT_NAVY); else g_tft.setTextColor(TFT_YELLOW,TFT_NAVY);
          }
          g_tft.drawString(strData,0, yDraw, 1);
        }
        if ((msg.id == ID_DISPLAYON) || (msg.id == ID_ALERT)) lastScreensaverMS = millis();
        if (msg.id == ID_REFESHBUTTONS) {
          switchScreenSaverEnabled.draw(v_switchScreenSaverEnabled);
          switchSoundDisabled.draw(v_switchSoundDisabled);
          switchPIREnabled.draw(v_switchPIREnabled);
          switchWiFiEnabled.draw(v_switchWiFiEnabled);
          switchDemoModeEnabled.draw(v_switchDemoModeEnabled);
          switchMailAlert.draw(g_mailAlert.getFromEEPROM());
        }
        if (msg.id == ID_QRCODE) {
          // Create the QR code
          esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
          cfg.display_func = drawQrcode;
          cfg.max_qrcode_version=5; // 37x37 modules
          cfg.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;

          esp_err_t err = esp_qrcode_generate(&cfg,  msg.strData);

          if (err != ESP_OK) {
            SERIALDEBUG.println("Error: Can not create QR code");
          } else {
            qrcodePending = true;
          }
        }
        if ((msg.id == ID_NOQRCODE) && qrcodePending) restoreDefaultDisplayPending = true; // Clear QR code display
        if (msg.id == ID_BEEP) beep(LONGBEEP);
        if (msg.id == ID_RESETMINMAX) {
          sensorData emptySensorData;
          datasetMin = emptySensorData;
          datasetMax = emptySensorData;
          g_minDataset.setToEEPROM(datasetMin);
          g_maxDataset.setToEEPROM(datasetMax);
          initialDisplay = true;
        }
      }

      // Demo mode changed => Reset display
      if ((lastDemoModeEnabled != v_demoModeEnabled) && !qrcodePending) {
        for (int i=0;i<GRAPHDATAMAXITEMS;i++) { graphData[i]=GRAPHDATANODATA; graphHour[i]=GRAPHDATANODATA; };
        graphLastPos=0;
        g_tft.fillRect(0,SPRITEY,graphSprite.width(),graphSprite.height(),COLORBACKGROUND); // Overwrite sprite area
        // Force redraw of displayed values
        sensor1Temperature.resetDrawn();
        sensor2Temperature.resetDrawn();
        sensor3Temperature.resetDrawn();
        sensor1Humidity.resetDrawn();
        sensor2Humidity.resetDrawn();
        sensor3Humidity.resetDrawn();
        sensor2Pressure.resetDrawn();
        sensor3Switches.resetDrawn();
        sensor1LowBattery.resetDrawn();
        sensor3LowBattery.resetDrawn();
        sensor5LowBattery.resetDrawn();

        if (!v_demoModeEnabled) {
          g_graph.getFromEEPROM(graphData, graphHour,graphLastPos);
          initialDisplay = true;
        }
        lastDemoModeEnabled = v_demoModeEnabled;
      }
      // Preload current dataset, min and max from EEPROM at startup/init
      if (initialDisplay) {
        if (g_lastDataset.existsInEEPROM()) datasetCurrent = g_lastDataset.getFromEEPROM();
        if (g_minDataset.existsInEEPROM()) datasetMin = g_minDataset.getFromEEPROM();
        if (g_maxDataset.existsInEEPROM()) datasetMax = g_maxDataset.getFromEEPROM();
      }
      // Process dataset from queue or preloaded 
      if (initialDisplay || (xQueueReceive( g_displayDatQueue,&datasetCurrent , 0 ) == pdPASS)) {

        ptrTimeinfo = localtime ( &datasetCurrent.time );

        // Store current value in list at next position for graph
        if ((datasetCurrent.sensor3Temperature != NOVALIDTEMPERATUREDATA) && !initialDisplay) {
          if ((graphHour[graphLastPos] != ptrTimeinfo->tm_hour) || v_demoModeEnabled) { // Prevent duplicate entries in the same hour
            graphLastPos++;
            if (graphLastPos > GRAPHDATAMAXITEMS - 1) graphLastPos = 0;
            if (v_demoModeEnabled) graphHour[graphLastPos] = (graphLastPos % 24); else graphHour[graphLastPos]=ptrTimeinfo->tm_hour;
            graphData[graphLastPos]=round(datasetCurrent.sensor3Temperature/10.0f)+GRAPHDATAOFFSET;
            if (!v_demoModeEnabled) g_graph.setToEEPROM(graphData, graphHour,graphLastPos);
          }
        }

        if (!qrcodePending) { // Skip drawings when displaying a QR code
          g_tft.setTextColor(COLORFONT,COLORBACKGROUND);

          // ------------- Show battery states --------------
          sensor1LowBattery.draw();
          sensor3LowBattery.draw();
          sensor5LowBattery.draw();

          // ------------------ Temperature -----------------
          sensor1Temperature.drawValue();
          sensor2Temperature.drawValue();
          sensor3Temperature.drawValue();

          // ------------------ Humidity -----------------
          sensor1Humidity.drawValue();
          sensor2Humidity.drawValue();
          sensor3Humidity.drawValue();

          // ------------------ Pressure -----------------
          sensor2Pressure.drawValue();

          // ------------------ Window sensors -----------------
          sensor3Switches.draw();

          // ------------------ Timestamp for last sensor data -----------------
          g_tft.setTextDatum(MR_DATUM);
          x = g_tft.textWidth("88:88:88", 4);
          y = 144;

          g_tft.setTextPadding( x );
          if (datasetCurrent.time > 0) snprintf(strData,MAXSTRDATALENGTH+1,"%02d:%02d:%02d",ptrTimeinfo->tm_hour,ptrTimeinfo->tm_min,ptrTimeinfo->tm_sec); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
          g_tft.drawString(strData,x,y,4);

          g_tft.setTextPadding( g_tft.textWidth("88.", 1) );
          g_tft.setTextDatum(TL_DATUM);
          if (datasetCurrent.time > 0) snprintf(strData,MAXSTRDATALENGTH+1,"%02d.",ptrTimeinfo->tm_mday); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
          g_tft.drawString(strData,x+1,y-12,1);
          g_tft.setTextDatum(ML_DATUM);
          if (datasetCurrent.time > 0) snprintf(strData,MAXSTRDATALENGTH+1,"%02d.",ptrTimeinfo->tm_mon+1); else snprintf(strData,MAXSTRDATALENGTH+1,"-");
          g_tft.drawString(strData,x+1,y,1);
          g_tft.setTextPadding(0);
          g_tft.setTextDatum(TL_DATUM);

          // ------------------ Graph -----------------

          // Get min/max
          byte graphDataMinValue = GRAPHDATANODATA;
          byte graphDataMaxValue = 0;
          for (int i=0;i<GRAPHDATAMAXITEMS;i++) {
            if (graphData[i] != NOVALIDHUMIDITYDATA) {
              if (graphData[i] < graphDataMinValue) graphDataMinValue = graphData[i];
              if (graphData[i] > graphDataMaxValue) graphDataMaxValue = graphData[i];
            }
          }

          // Create line graph
          if ((graphDataMaxValue - graphDataMinValue) > 0) {
            graphSprite.fillSprite(TFT_BLACK);

            // First: Create the grid
            graphSprite.drawFastHLine(0,0,g_tft.width(),TFT_DARKGREY);
            graphSprite.drawFastHLine(0,39,g_tft.width(),TFT_DARKGREY);

            graphIterationPos = graphLastPos;
            for (int i=0;i<GRAPHDATAMAXITEMS;i++) {
              graphIterationPos++; // Iterate from oldest to newest value
              if (graphIterationPos > GRAPHDATAMAXITEMS-1) graphIterationPos = 0;

              if (graphData[graphIterationPos] != GRAPHDATANODATA) {

                if (graphHour[graphIterationPos] == 0) { // Long grid line at 00:00
                  graphSprite.drawFastVLine(
                    g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i),
                    1, 38,TFT_DARKGREY);
                } else {
                  if (graphHour[graphIterationPos] == 12) { // Middle size grid line at 12:00/noon
                    graphSprite.drawFastVLine(
                      g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i),
                      1, 8,TFT_DARKGREY);
                    graphSprite.drawFastVLine(
                      g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i),
                      31,8,TFT_DARKGREY);
                  } else {
                    // Default short grid lines
                    graphSprite.drawFastVLine(
                      g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i),
                      1, 4,TFT_DARKGREY);
                    graphSprite.drawFastVLine(
                      g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i),
                      35,4,TFT_DARKGREY);
                  }
                }
              }
            }

            // 0-line
            if ((graphDataMaxValue-GRAPHDATAOFFSET > 0) && (graphDataMinValue-GRAPHDATAOFFSET < 0)) {
              for (int i = 0;i < g_tft.width()/5;i++)
                graphSprite.drawPixel(i*5,39 - 39 * ((float)(GRAPHDATAOFFSET-graphDataMinValue)/(graphDataMaxValue - graphDataMinValue)),COLORFONT);
            }
            
            // Second: Show min/max values
            // Note: Font size 1 in this sprite gave me an esp32 exception
            x = 0;
            y = 2;
            graphSprite.setTextColor(TFT_DARKGREY,COLORBACKGROUND);
            graphSprite.setTextDatum(TL_DATUM);
            snprintf(strData,MAXSTRDATALENGTH+1,GRAPHDATAUNITFORMAT,graphDataMaxValue-GRAPHDATAOFFSET);
            graphSprite.drawString(strData,x,y,2);
            x = g_tft.width()-1;
            graphSprite.setTextDatum(TR_DATUM);
            graphSprite.drawString(strData,x,y,2);

            y = 38;
            x = 0;
            graphSprite.setTextDatum(BL_DATUM);
            snprintf(strData,MAXSTRDATALENGTH+1,GRAPHDATAUNITFORMAT,graphDataMinValue-GRAPHDATAOFFSET);
            graphSprite.drawString(strData,x,y,2);
            graphSprite.setTextPadding(0);
            x = g_tft.width()-1;
            graphSprite.setTextDatum(BR_DATUM);
            graphSprite.drawString(strData,x,y,2);

            // Third: Draw line graph
            graphIterationPos = graphLastPos;
            for (int i=0;i<GRAPHDATAMAXITEMS-1;i++) {
              graphIterationPos++; // Iterate a from oldest to newest value
              if (graphIterationPos > GRAPHDATAMAXITEMS-1) graphIterationPos = 0;
              graphNextPos = graphIterationPos+1; // Next value b to make line from a to b
              if (graphNextPos > GRAPHDATAMAXITEMS-1) graphNextPos = 0;

              if (graphData[graphIterationPos] != GRAPHDATANODATA) {
                graphSprite.drawLine(
                  g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i),
                  39 - 39 * ((float)(graphData[graphIterationPos]-graphDataMinValue)/(graphDataMaxValue - graphDataMinValue)) ,
                  g_tft.width()-1 - ((g_tft.width()-1)/(GRAPHDATAMAXITEMS-1))*(GRAPHDATAMAXITEMS-1 - i-1),
                  39 - 39 * ((float)(graphData[graphNextPos]-graphDataMinValue)/(graphDataMaxValue - graphDataMinValue)),
                  COLORFONT);
              }
            }
            graphSprite.pushSprite(0,SPRITEY);
          }
        }
        initialDisplay = false;
        // Store current, min and max dataset to EEPROM
        if (!v_demoModeEnabled) {
          g_lastDataset.setToEEPROM(datasetCurrent);
          g_minDataset.setToEEPROM(datasetMin);
          g_maxDataset.setToEEPROM(datasetMax);
        }
      }

      if (digitalRead(TFT_LED) == LOW) { // Is display powered off/screensaver active?
        if (v_touchedTFT) { // touch IRQ?
          lastScreensaverMS = millis();
          detachInterrupt(TIRQ_PIN); // g_tft.getTouch pulls IRQ pin to LOW and would cause next interrupt
          v_touchedTFT = false;
        }
      } else {
        if (g_tft.getTouch(&touchY, &touchX)) { // Touch pad was pressed?
          // Fix touch x/y when using setRotation(0) in TFT_eSPI-Lib
          touchX = ((240 * touchX) / 320);
          touchY = ((320 * touchY) / 240);
          lastScreensaverMS = millis();

          if (digitalRead(TFT_LED) == HIGH) { // Is display powered on?
            if (millis() - lastTouchMS > 1000) touchWaitingRelease = false;

            if ((millis() - lastTouchMS > 300) && !touchWaitingRelease) {
              y = 200; // Begin of the button area
              if ((touchY < y) && qrcodePending) {
                restoreDefaultDisplayPending = true;
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
              if ((touchX < 80) && (touchY > y) && (touchY < y+32)) {
                v_switchScreenSaverEnabled = !v_switchScreenSaverEnabled;
                switchScreenSaverEnabled.draw(v_switchScreenSaverEnabled);
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
              if ((touchX > 80) && (touchX < 80+80) && (touchY > y) && (touchY < y+32)) {
                v_switchSoundDisabled = !v_switchSoundDisabled;
                switchSoundDisabled.draw(v_switchSoundDisabled);
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
              if ((touchX > 80+80) && (touchY > y) && (touchY < y+32)) {
                v_switchPIREnabled = !v_switchPIREnabled;
                v_detectedPIR = false;
                switchPIREnabled.draw(v_switchPIREnabled);
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
              y = y + 32; // Next line
              if ((touchX < 80) && (touchY > y) && (touchY < y+32)) {
                v_switchWiFiEnabled = !v_switchWiFiEnabled;
                switchWiFiEnabled.draw(v_switchWiFiEnabled);
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
              if ((touchX > 80) && (touchX < 80+80) && (touchY > y) && (touchY < y+32)) {
                v_switchDemoModeEnabled = !v_switchDemoModeEnabled;
                switchDemoModeEnabled.draw(v_switchDemoModeEnabled);
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
              if ((touchX > 80+80) && (touchY > y) && (touchY < y+32) && g_mailAlert.getFromEEPROM()) {
                g_mailAlert.setToEEPROM(false);
                v_pendingBlynkMailAlert = clear;
                switchMailAlert.draw(g_mailAlert.getFromEEPROM());
                lastTouchMS = millis();
                beep(SHORTBEEP);
                touchWaitingRelease = true;
              }
            }
          } else {
            lastTouchMS = millis(); // Debounce when display is powered on
            touchWaitingRelease = true;
          }
        } else {
          // Screen not touched
          touchWaitingRelease = false;
        }
      }
      // Display time
      if (((millis() - lastTime) >= 1000) && !qrcodePending) {
        time(&now);
        ptrTimeinfo = localtime ( &now );

        g_tft.setTextDatum(ML_DATUM);
        g_tft.setTextColor(COLORFONT,COLORBACKGROUND);

        x = g_tft.width()/2 + 16;
        y = 144;

        g_tft.setTextPadding( g_tft.textWidth("88:88:88", 4) );
        snprintf(strData,MAXSTRDATALENGTH+1,"%02d:%02d:%02d",ptrTimeinfo->tm_hour,ptrTimeinfo->tm_min,ptrTimeinfo->tm_sec);
        g_tft.drawString(strData,x,y,4);

        lastTime = millis();
      }

      // Restore default screen after a QR code display
      if (restoreDefaultDisplayPending) {
        drawBmp("/gui01.bmp", 0, 0);
        qrcodePending = false;
        // Force redraw of displayed values
        sensor1Temperature.resetDrawn();
        sensor2Temperature.resetDrawn();
        sensor3Temperature.resetDrawn();
        sensor1Humidity.resetDrawn();
        sensor2Humidity.resetDrawn();
        sensor3Humidity.resetDrawn();
        sensor2Pressure.resetDrawn();
        sensor3Switches.resetDrawn();
        sensor1LowBattery.resetDrawn();
        sensor3LowBattery.resetDrawn();
        sensor5LowBattery.resetDrawn();

        switchScreenSaverEnabled.resetDrawn();
        switchSoundDisabled.resetDrawn();
        switchPIREnabled.resetDrawn();
        switchWiFiEnabled.resetDrawn();
        switchDemoModeEnabled.resetDrawn();
        switchMailAlert.resetDrawn();

        switchScreenSaverEnabled.draw(v_switchScreenSaverEnabled);
        switchSoundDisabled.draw(v_switchSoundDisabled);
        switchPIREnabled.draw(v_switchPIREnabled);
        switchWiFiEnabled.draw(v_switchWiFiEnabled);
        switchDemoModeEnabled.draw(v_switchDemoModeEnabled);
        switchMailAlert.draw(g_mailAlert.getFromEEPROM());

        initialDisplay = true;        
        restoreDefaultDisplayPending = false;
      }
      
      // Power off display when screensaver timeout is reached
      if ((millis() - lastScreensaverMS > SCREENSAVERMS) && v_switchScreenSaverEnabled) {
        digitalWrite(TFT_LED,LOW);
        attachInterrupt(TIRQ_PIN, TouchISR, FALLING); // Enable touch IRQ
      } else {
        digitalWrite(TFT_LED,HIGH);
      }

      xSemaphoreGive( g_semaphoreSPIBus );
    } else {
      SERIALDEBUG.println("Error: SPI Semaphore Timeout");
      beep();
      beep();
      beep();
    }
    vTaskDelay(1 / portTICK_PERIOD_MS); // Give lower priority tasks a chance
  }
}
