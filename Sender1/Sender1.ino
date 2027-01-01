/*
 * Project: Sender1 (Ding8)
 * Description:
 * Sends temperature, humidity and battery state every 30 minutes
 * via a 433MHz-ASK 32-bit signal to a receiver
 *
 * License: 2-Clause BSD License
 * Copyright (c) 2023-2027 codingABI
 * For details see: License.txt
 *
 * created by codingABI https://github.com/codingABI/SenderReceiver
 *
 * External code:
 * getBandgap() from https://forum.arduino.cc/t/measuring-battery-voltage-conditionally/319327/5
 * For details see externalCode.ino
 *
 * Used external libraries from Arduino IDE Library Manager
 * - RCSwitch (by sui77,fingolfin)
 * - DHT sensor library (by Adafruit)
 *
 * Hardware:
 * - Microcontroller ATmega328P (without crystal, in 8 MHz-RC mode. Board manager: "ATmega328 on a breadboard (8 MHz internal clock)" )
 * - DHT22 sensor
 * - 433MHz FS1000A sender
 * - 3x AA-Batteries without voltage regulation (runtime >9 months, dependent on usage of rechargeable or normal batteries)
 * - Control LED (blinks every 8 seconds) which can be enabled by a physical jumper
 *
 * History:
 * 20230106, Initial version with PCB
 * 20260821, Send temperature in 0.5 degree resolution, Add parity to signal
 */
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <RCSwitch.h>
#include <DHT.h>

// -------- Pin definitions --------
#define LED_PIN 6 // Led pin
#define SENDER_PIN 7 // 433 MHz sender
#define VCCOUTPUT_PIN 8 // Switchable Vcc for DHT sensor and 433-MHz sender
#define DHT_PIN 4 // DHT Sensor
#define SWITCH1_PIN 2 // for future use
#define SWITCH2_PIN 3 // for future use

#define RCSIGNATURE 0b00111000000000000000000000000000UL // Signature for 433MHz signals (only the first 5 bits are the signature)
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

// Invalid sensor values (to distinguish valid values). All bits in sent signal data will be 1
#define NOVALIDHUMIDITYDATA_SENDER1 127
#define NOVALIDTEMPERATUREDATA_SENDER1 (255-80)/2.0f;

// -------- Global variables --------
#define NOVALUEKNOWN 255
float g_lastValue = NOVALUEKNOWN; // Last sensor value

// Get odd parity bit for an unsigned long value
byte getUnsignedLongOddParity(unsigned long value, byte firstBit=0, byte lastBit=31);
byte getUnsignedLongOddParity(unsigned long value, byte firstBit, byte lastBit) {
  bool odd = false;
  for (byte i=firstBit; i<=lastBit; i++) {
    if ((value >> i) & 1) odd = !odd;
  }
  return (odd ? 0:1);
}

// Sleep for X seconds
void sleep(int seconds) {
  for(int i=0; i < seconds/8; i++) { // Repeat 8 second intervals from WatchdogTimer to reach the needed seconds
    set_sleep_mode(SLEEP_MODE_PWR_DOWN); // Set sleep mode to "Power-down"
    cli();
    sleep_enable(); // Set SE bit in SMCR register (Required for sleep_mode)
    sei();
    sleep_cpu(); // Goto sleep mode
    sleep_disable(); // Disable SE bit from SMCR register

    enableWatchdogTimer(); // Reenable Watchdog (without the ISR will be startet once and the device resets)

    pinMode(LED_PIN,OUTPUT);
    digitalWrite(LED_PIN,HIGH);
    delay(50);
    pinMode(LED_PIN,INPUT);
  }
}

// Enable WatchdogTimer
void enableWatchdogTimer() {
  noInterrupts();
  // Set bit 3+4 (WDE+WDCE bits)
  // From Atmel datasheet: "...Within the next four clock cycles, write the WDE and
  // watchdog prescaler bits (WDP) as desired, but with the WDCE bit cleared.
  // This must be done in one operation..."
  WDTCSR = WDTCSR | B00011000;
  // Set Watchdog-Timer duration to 8 seconds
  WDTCSR = B00100001;
  // Enable Watchdog interrupt by WDIE bit and enable device reset via 1 in WDE bit.
  // From Atmel datasheet: "...The third mode, Interrupt and system reset mode, combines the other two modes by first giving an interrupt and then switch to system reset mode. This mode will for instance allow a safe shutdown by saving critical parameters before a system reset..."
  WDTCSR = WDTCSR | B01001000;
  interrupts();
}

// Interrupt service routine for the Watchdog-Timer
ISR(WDT_vect) {
}

void setup() {
  enableWatchdogTimer(); // Watchdog timer
}

void loop(){
  float temperature, humidity, currentValue;
  int id = 1;
  int Vcc = 0;
  RCSwitch mySwitch = RCSwitch();
  int oldADCSRA = 0;
  int lowBattery = 0;
  unsigned long sendData = 0;
  DHT dht(DHT_PIN, DHT22);

  // Enable Vcc for DHT and sender
  pinMode(VCCOUTPUT_PIN,OUTPUT);
  digitalWrite(VCCOUTPUT_PIN,HIGH);

  dht.begin();

  // 433MHz sequence
  pinMode(SENDER_PIN,OUTPUT);
  // Enable transmit
  mySwitch.enableTransmit(SENDER_PIN);
  // Reduce packets
  mySwitch.setRepeatTransmit(5);

  Vcc = getBandgap();
  humidity=NAN;
  temperature=NAN;
  bool acceptableValues = false;
  byte maxLoops=10;
  do { // Repeat measurements while "Not a number" or temperature difference is higher then 10 degree since last measurement
    delay(2500); // Wait 2 secs for DHT

    currentValue = dht.readHumidity();
    if (!isnan(currentValue) && (currentValue <= 100.0f)) humidity = currentValue;

    currentValue = dht.readTemperature();
    if (!isnan(currentValue) && !((currentValue < -40.0f) ||(currentValue > 80.0f))) temperature = currentValue; // DHT22 range -40 to 80 degree

    maxLoops--;
    wdt_reset();

    if (!isnan(humidity) && !isnan(temperature) && ((g_lastValue == NOVALUEKNOWN) || (abs(temperature - g_lastValue) <= 10))) acceptableValues = true;
  } while ((acceptableValues == false) && (maxLoops > 0));

  if (!isnan(temperature)) g_lastValue = temperature; else g_lastValue = NOVALUEKNOWN;

  // Enable battery warning
  if (Vcc < 320 ) lowBattery=1; else lowBattery=0;

  // Mark not a number as invalid data
  if (isnan(humidity)) humidity = NOVALIDHUMIDITYDATA_SENDER1;
  if (isnan(temperature)) temperature = NOVALIDTEMPERATUREDATA_SENDER1;

  // Prepare signal
  sendData = RCSIGNATURE +
    (((unsigned long) id & 7) << 24) +
    ((unsigned long) lowBattery << 23) +
    (((((unsigned long) Vcc+5)/10) & 63) << 17) +
    (((round(humidity) & 127) << 9)) +
    (((round(temperature * 2) + 80) & 255) << 1);
  sendData &= 0xFFFFFFFE; // Ensure first bit is free for parity
  sendData |= getUnsignedLongOddParity(sendData); // Set parity

  // Send signal
  mySwitch.send(sendData, 32);

  mySwitch.disableTransmit();

  wdt_reset();

  // Save ADC status
  oldADCSRA = ADCSRA;
  // Disable ADC
  ADCSRA = 0;
  // Disable TWI (Two Wire Interface) = I2C
  TWCR = 0;

  pinMode(SENDER_PIN,INPUT);
  digitalWrite(VCCOUTPUT_PIN,LOW);
  pinMode(VCCOUTPUT_PIN,INPUT);
  pinMode(DHT_PIN,INPUT);

  // Sleep mode
  sleep(1800+random(30)); // Sleep for ~30 minutes (With a random offset to avoid collisions with other sensors)

  // Restore ADC
  ADCSRA = oldADCSRA;
}
