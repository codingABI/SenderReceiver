/* ----- Classes for EEPROM reads/writes protected with a semaphore -----
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 */
#pragma once

#include <EEPROM.h>
#include "definitions.h"

// Timeout in millisecs for EEPROM semaphore
#define EEPROM_SEMAPHORETIMEOUTMS 10000
// First byte at start in EEPROM
#define EEPROM_SIGNATURE 9
// Second byte at start in EEPROM
#define EEPROM_VERSION 1
// Length for EEPROM_SIGNATURE and EEPROM_VERSION
#define EEPROM_HEADERSIZE 2

// Base class for EEPROM reads/writes protected with a semaphore
class spEEPROM {
  public:
    spEEPROM() {
      initSemaphore();
      m_startAddr = nextAddr;
      nextAddr += EEPROM_HEADERSIZE;
    }
    static unsigned int getNextAddr() {
      return nextAddr;
    }
    bool existsInEEPROM() {
      bool result = false;
      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) result = true;
      xSemaphoreGive(semaphore);
      return result;
    }
  protected:
    // Take EEPROM semaphore
    void takeSemaphore() {
      configASSERT(xSemaphoreTake(semaphore, EEPROM_SEMAPHORETIMEOUTMS / portTICK_PERIOD_MS) == pdTRUE);
    }
    // Write signature and version
    void writeHeader(unsigned int &addr) {
      EEPROM.write(addr,EEPROM_SIGNATURE);
      addr+=sizeof(byte);
      EEPROM.write(addr,EEPROM_VERSION);
      addr+=sizeof(byte);
    }
    // Check signature and version
    bool checkHeader(unsigned int &addr) {
      bool result = false;
      if ((EEPROM.read(addr) == EEPROM_SIGNATURE)
        && (EEPROM.read(addr+1) == EEPROM_VERSION) )
        result = true;
      addr+=EEPROM_HEADERSIZE;
      return result;
    }
    static SemaphoreHandle_t semaphore;
    static unsigned int nextAddr;
    unsigned int m_startAddr;
  private:
    void initSemaphore() {
      if (semaphore == NULL) {
        semaphore = xSemaphoreCreateMutex();
        configASSERT(semaphore);
        xSemaphoreGive(semaphore);
      }
    }
};

// Init for static class variables
unsigned int spEEPROM::nextAddr = 0;
SemaphoreHandle_t spEEPROM::semaphore = NULL;

// Derived class for a byte
class spEEPROM_byte : public spEEPROM {
  public:
    // Constructor
    spEEPROM_byte(byte init) {
      m_default = init;
      nextAddr += sizeof(byte);
    }
    // Get value
    byte getFromEEPROM() {
      byte result = m_default; // Default value

      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) result = EEPROM.read(addr);
      xSemaphoreGive(semaphore);
      return result;
    }
    // Set value
    void setToEEPROM(byte value) {
      unsigned int addr = m_startAddr;
      takeSemaphore();
      writeHeader(addr);
      EEPROM.write(addr,value);
      EEPROM.commit();
      xSemaphoreGive(semaphore);
    }
  private:
    byte m_default; // Default value
};

// Derived class for a word
class spEEPROM_word : public spEEPROM {
  public:
    // Constructor
    spEEPROM_word(word init) {
      m_default = init;
      nextAddr += sizeof(word);
    }
    // Get value
    word getFromEEPROM() {
      word result = m_default; // Default value

      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) {
        result = (EEPROM.read(addr) << 8);
        addr+=sizeof(byte);
        result += EEPROM.read(addr);
      }
      xSemaphoreGive(semaphore);
      return result;
    }
    // Set value
    void setToEEPROM(word value) {
      unsigned int addr = m_startAddr;
      takeSemaphore();
      writeHeader(addr);
      EEPROM.write(addr,(value>>8) & 0xff);
      addr+=sizeof(byte);
      EEPROM.write(addr,value & 0xff);
      EEPROM.commit();
      xSemaphoreGive(semaphore);
    }
  private:
    word m_default; // Default value
};

// Derived class for a time_t
class spEEPROM_time_t : spEEPROM {
  public:
    // Constructor
    spEEPROM_time_t(time_t init) {
      m_default = init;
      nextAddr += sizeof(time_t);
    }
    // Get value
    time_t getFromEEPROM() {
      time_t result = m_default; // Default value

      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) EEPROM.get(addr,result);
      xSemaphoreGive(semaphore);
      return result;
    }
    // Set value
    void setToEEPROM(time_t value) {
      unsigned int addr = m_startAddr;
      takeSemaphore();
      writeHeader(addr);
      EEPROM.put(addr,value);
      EEPROM.commit();
      xSemaphoreGive(semaphore);
    }
  private:
    time_t m_default; // Default value
};

// Derived class for a null terminated character array
class spEEPROM_cstr : public spEEPROM {
  public:
    // Constructor
    spEEPROM_cstr(char init[],unsigned int maxChars, bool encrypted=false) {
      m_default = NULL;
      m_encrypted = encrypted;
      m_maxChars = maxChars;
      configASSERT(init != NULL);

      int initLength = strlen(init)+1;
      m_default = (char*) malloc (initLength+1);
      configASSERT(m_default != NULL);
      snprintf(m_default,initLength+1,"%s",init);
      nextAddr += (sizeof(char)*(m_maxChars+1));
    }
    // Destructor
    ~spEEPROM_cstr()
    {
      // Free memory for default value, if needed
      if (m_default != NULL) {
        free(m_default);
        m_default = NULL;
      }
    }
    // Get value
    void getFromEEPROM(char cstr[]) {
      configASSERT(cstr);
      configASSERT(m_default);

      snprintf(cstr,m_maxChars+1,"%s",m_default);
      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) {
        for (int i=0;i<=m_maxChars;i++) {
          if (m_encrypted)
            cstr[i] = EEPROM.read(addr)-g_eepromenc[i%(strlen(g_eepromenc))];
          else
            cstr[i] = EEPROM.read(addr);
          addr+=sizeof(byte);
        }
        cstr[m_maxChars] = '\0'; // Prevent unterminated cstr
      }
      xSemaphoreGive(semaphore);
    }
    // Set value
    void setToEEPROM(char cstr[]) {
      configASSERT(cstr);

      unsigned int addr = m_startAddr;
      takeSemaphore();
      writeHeader(addr);
      for (int i=0;i<=m_maxChars;i++) {
        if (m_encrypted)
          EEPROM.write(addr,cstr[i]+g_eepromenc[i%(strlen(g_eepromenc))]);
        else
          EEPROM.write(addr,cstr[i]);
        addr+=sizeof(byte);
      }
      EEPROM.commit();
      xSemaphoreGive(semaphore);
    }
  private:
    unsigned int m_maxChars; // Max. chars (without trailing \0)
    char *m_default; // Default value
    bool m_encrypted;
};

// Derived class for line graph data
class spEEPROM_graph : public spEEPROM {
  public:
    // Constructor
    spEEPROM_graph() {
      nextAddr += (sizeof(char)*(GRAPHDATAMAXITEMS*2+1));
    }
    // Get value
    void getFromEEPROM(byte graphData[], byte graphHour[],byte &graphLastPos) {
      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) {
        for (int i=0;i<GRAPHDATAMAXITEMS;i++) {
          graphData[i] = EEPROM.read(addr);
          addr+=sizeof(byte);
          graphHour[i] = EEPROM.read(addr);
          addr+=sizeof(byte);
        }
        graphLastPos = EEPROM.read(addr);
      }
      xSemaphoreGive(semaphore);
    }
    // Set value
    void setToEEPROM(byte graphData[], byte graphHour[],byte graphLastPos) {
      unsigned int addr = m_startAddr;
      takeSemaphore();
      writeHeader(addr);
      for (int i=0;i<GRAPHDATAMAXITEMS;i++) {
        EEPROM.write(addr,graphData[i]);
        addr+=sizeof(byte);
        EEPROM.write(addr,graphHour[i]);
        addr+=sizeof(byte);
      }
      EEPROM.write(addr,graphLastPos);
      EEPROM.commit();
      xSemaphoreGive(semaphore);
    }
};

// Derived class for a sensor data set
class spEEPROM_sensorData : public spEEPROM {
  public:
    // Constructor
    spEEPROM_sensorData() {
      nextAddr += sizeof(sensorData);
    }
    // Get value
    sensorData getFromEEPROM() {
      sensorData result;
      unsigned int addr = m_startAddr;
      takeSemaphore();
      if (checkHeader(addr)) EEPROM.get(addr,result);
      xSemaphoreGive(semaphore);
      return result;
    }
    // Set value
    void setToEEPROM(sensorData value) {
      unsigned int addr = m_startAddr;
      takeSemaphore();
      writeHeader(addr);
      EEPROM.put(addr,value);
      EEPROM.commit();
      xSemaphoreGive(semaphore);
    }
};
