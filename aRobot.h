/* ---------------------------------------------------------------------------- */
/*    Copyright (C) 2021 Alexandre Campo                                        */
/*                                                                              */
/*    This file is part of the SmartWater robot software, a water quality       */
/*    monitoring robot developed in Brussels.                                   */
/*                                                                              */
/*    The SmartWater robot software is free software: you can                   */
/*    redistribute it and/or modify it under the terms of the GNU General       */
/*    Public License as published by the Free Software Foundation, either       */
/*    version 3 of the License, or (at your option) any later version.          */
/*                                                                              */
/*    The SmartWater robot software is distributed in the hope that it          */
/*    will be useful, but WITHOUT ANY WARRANTY; without even the implied        */
/*    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.          */
/*    See the GNU General Public License for more details.                      */
/*                                                                              */
/*    You should have received a copy of the GNU General Public License         */
/*    along with the SmartWater robot software.  If not, see                    */
/*    <http://www.gnu.org/licenses/>.                                           */
/* ---------------------------------------------------------------------------- */

// This code runs on the SmartWater robot, which is released under an open license
// See https://github.com/AlexandreCampo/smartwater-firmware

// Arduino libraries:
//   GPS: https://github.com/mikalhart/TinyGPSPlus
//   LoRaWAN: https://github.com/mcci-catena/arduino-lmic
//   internal humidity and temperature: https://github.com/Sensirion/arduino-i2c-sht4x
// The drivers of the GPIO expanders, of the ADS1100 and of the Atlas sensors are part of this repository.


#ifndef AROBOT_H
#define AROBOT_H


// PCB_VERSION selects the hardware version of the main board:
// 41: v4.1
// 42: v4.2, diameter of 95 mm, addresses of the two converters exchanged
// 43: v4.3, addresses in the final order
// 44: v4.4, main expander TCA9535 instead of TCA9539
// 45: v4.5, the I2C bus can be switched off (i2c_en), on the main board and on the sensor board

#define PCB_VERSION 45
#define PCB_MOD_I2C 1
#define SB_MOD_I2C 1

// system
#include "Arduino.h"
#include <functional>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <esp_adc_cal.h>
#include <WiFi.h>
#include "BluetoothSerial.h"


// uncomment if you need feedback from ESP
#define AR_DEBUG


// Pin definitions
#define AR_LEDSTRIP_CLOCK_PIN 14
#define AR_LEDSTRIP_DATA_PIN 13
#define AR_LEDSTRIP_NUM_LEDS 5

#define AR_LORA_RST_PIN 15
#define AR_LORA_CS_PIN 2
#define AR_LORA_G0_PIN 12
#define AR_LORA_G1_PIN 4

#define AR_BUZZER_PWM 5
#define AR_RX0ALT 0
#define AR_RX1 16
#define AR_TX1 17
#define AR_PWM1 25
#define AR_RESET_CTRL 26
#define AR_PUSH_BUTTON1 27
#define AR_PWM3 32
#define AR_PWM2 33
#define AR_ENCODER_B 34
#define AR_ENCODER_A 35
#define AR_GPS_PPS 36
#define AR_MODEM_INT 39


// the interrupt of the IMU can use pin 27 (AR_PUSH_BUTTON1) with a solder jumper

#define AR_MAX_RTC_RAM 2000


#if (PCB_VERSION >= 42)

// GPIO expander pins
enum Device
    {
        AR_LORA,
        AR_BATSENSE,
        AR_GPS,
        AR_HT,
        AR_MODEM,
        AR_SENSORBOARD,
        AR_IMU,
#if (PCB_MOD_I2C == 1)
        AR_I2C,
#else
        AR_BUZZER,
#endif
        AR_PUSH_BUTTON2,
        AR_VPOWER,
        AR_INB1,
        AR_INA1,
        AR_INB2,
        AR_INA2,
        AR_INA3,
        AR_INB3
    };

// Sensorboard GPIO expander pins
enum DeviceSensorBoard
    {
        AR_PH,
        AR_OXYGEN,
        AR_TEMPERATURE,
        AR_CONDUCTIVITY,
        AR_TURBIDITY,
#if (SB_MOD_I2C == 1)
        AR_SBI2C
#endif
    };

#else

// GPIO expander pins
enum Device
    {
        AR_BATSENSE,
        AR_LORA,
        AR_GPS,
        AR_SENSORBOARD,
        AR_MODEM,
        AR_HT,
        AR_IMU,
        AR_I2C,
        AR_PUSH_BUTTON2,
        AR_VPOWER,
        AR_INB1,
        AR_INA1,
        AR_INB2,
        AR_INA2,
        AR_INA3,
        AR_INB3
    };

// Sensorboard GPIO expander pins
enum DeviceSensorBoard
    {
        AR_PH,
        AR_TEMPERATURE,
        AR_CONDUCTIVITY,
        AR_OXYGEN,
        AR_TURBIDITY
    };

#endif


// Hardware addresses
#define EXPANDER_ADDRESS 0x74
#define SENSORBOARD_ADDRESS 0x20

#include "ADS1100.h"
#define ADC_BATTERY_ADDRESS (ADS1100_DEFAULT_ADDRESS)
#define ADC_TURBIDITY_ADDRESS (ADS1100_DEFAULT_ADDRESS + 1)


// TCA9535 in some versions
#if (PCB_VERSION == 44)

#undef EXPANDER_ADDRESS
#define EXPANDER_ADDRESS 0x24

#endif

#if (PCB_VERSION == 41)

#undef EXPANDER_ADDRESS
#define EXPANDER_ADDRESS 0x25
#undef SENSORBOARD_ADDRESS
#define SENSORBOARD_ADDRESS 0x24

#endif

// Inverted ADC addresses
#if (PCB_VERSION == 42)

#undef ADC_BATTERY_ADDRESS
#undef ADC_TURBIDITY_ADDRESS
#define ADC_BATTERY_ADDRESS (ADS1100_DEFAULT_ADDRESS + 1)
#define ADC_TURBIDITY_ADDRESS (ADS1100_DEFAULT_ADDRESS)

#endif


class ARobot;

void arBluetoothTerminalTask (void * parameter);

// Helper classes
// ======================================================================
#include <TinyGPS++.h>

class Gps : public TinyGPSPlus
{
public:
    // use parent constructor
    using TinyGPSPlus::TinyGPSPlus;

    void begin();
    bool read(int timeout = 0);
};

// ======================================================================
#include "ADS1100.h"

class Turbidity : public ADS1100
{
public:
    // use parent constructor
    using ADS1100::ADS1100;

    float read();
};

// ======================================================================

class Battery : public ADS1100
{
public:
    // use parent constructor
    using ADS1100::ADS1100;

    float read();
};

// ======================================================================
#include <SensirionI2CSht4x.h>

class HumidityTemperature : public SensirionI2CSht4x
{
public:
    // use parent constructor
    using SensirionI2CSht4x::SensirionI2CSht4x;

    void begin();
    void sample();
    float readTemperature();
    float readHumidity();

    float humidity, temperature;
};

// ======================================================================
#include <lmic.h>

class Lorawan
{
public:
    lmic_t lmicBackup;
    bool txComplete;
    bool joined;

    void begin(bool restoreState = true);
    void end();
    void restoreState();
    void saveState();
    bool send(unsigned char* buffer, int size);
    bool join();
};

// ======================================================================
class Ledstrip
{
public:

    struct Rgbb
    {
        unsigned char r, g, b, brightness;

        Rgbb()
            {
                r = 0;
                g = 0;
                b = 0;
                brightness = 0;
            }

        Rgbb(unsigned char r, unsigned char g, unsigned char b, unsigned char brightness)
            {
                this->r = r;
                this->g = g;
                this->b = b;
                this->brightness = brightness;
            }
    };

    struct Hsvb
    {
        unsigned char h, s, v, brightness;

        Hsvb()
            {
                h = 0;
                s = 0;
                v = 0;
                brightness = 0;
            }

        Hsvb(unsigned char h, unsigned char s, unsigned char v, unsigned char brightness)
            {
                this->h = h;
                this->s = s;
                this->v = v;
                this->brightness = brightness;
            }
    };

    int maxPower = 31*255*3*5; // max 5 leds fully bright, 60mA per led

    Ledstrip() {};

    void begin();
    Rgbb hsvToRgb(Hsvb hsv);
    void writeColors(Hsvb* colors, int count);
    void setMaxPower(int maxPower);

    void off();

    void setAll(Rgbb c);
    void setAll(Hsvb hsv);

    void setFront(Rgbb col);
    void setRight(Rgbb col);
    void setLeft(Rgbb col);

    void setFront(Hsvb hsv);
    void setRight(Hsvb hsv);
    void setLeft(Hsvb hsv);

private:
    // without check of the power
    void writeByte(uint8_t b);
    void startFrame();
    void endFrame();
    void write(Rgbb color);
    void writeColors(Rgbb* colors, int count);
};

// drivers
#include "TCA9555.h" // main gpio expander (also drives the compatible TCA9535 and TCA9539)
#include "TCA9534.h" // sensorboard gpio expander

#include "atlasOemDO.h" // atlas OEM sensors
#include "atlasOemPH.h"
#include "atlasOemTemperature.h"
#include "atlasOemEC.h"


// Main class
// ======================================================================
class ARobot : public Print
{
public:
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Members
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    // devices
    Gps gps;
    Lorawan lorawan;
    Turbidity turbidity;
    Battery battery;
    AtlasOemDO oxygen;
    AtlasOemPH pH;
    AtlasOemTemperature temperature;
    AtlasOemEC conductivity;
    Ledstrip ledstrip;
    BluetoothSerial SerialBT;
    HumidityTemperature ht;

    // internal stuff
    static RTC_DATA_ATTR int id;
    static RTC_DATA_ATTR bool wasInDeepSleep;
    char btName[64] = {"SmartWater_XXX"};
    std::function<void(char*)> bluetoothTerminalCallback;
    TaskHandle_t loopTaskHandle;

    TCA9555 expander;
    TCA9534 sensorBoard;

    // keep track of expanders' pin states
    char expanderPinStates[16];
    char sensorBoardPinStates[8];

    // task to handle basic commands
    TaskHandle_t bluetoothTerminalHandle = NULL;

    // RTC memory (survives deep sleep)
    static RTC_DATA_ATTR char rtcRam[AR_MAX_RTC_RAM];
    int rtcRamPos = 0;
    esp_sleep_wakeup_cause_t wakeupReason;

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Methods
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    // empty constructor. Init is decided by user
    ARobot() {};

    void begin();

    int getId();
    void setId(int newId);

    // debug
    void beginBluetoothTerminal();
    void endBluetoothTerminal();
    void setBluetoothTerminalCallback(std::function<void(char*)>);
    void reset();

    size_t write(uint8_t c);
    size_t write(const uint8_t *buffer, size_t size);

    // control and check power paths
    bool enabled(Device d);
    bool enabled(DeviceSensorBoard d);
    void disableAllDevices();
    void enable(Device d);
    void enable(DeviceSensorBoard d);
    void disable(Device d);
    void disable(DeviceSensorBoard d);


    void lightSleep(uint64_t msec);
    void deepSleep(uint64_t msec);
    void getDeepSleepData(void* data, int size);
    void setDeepSleepData(void* data, int size);
    void setDeepSleepDataPointer(int pos);
    esp_sleep_wakeup_cause_t getWakeupReason();

    bool otaWifi(char* wifiSsid, char* wifiPass, char* url, char* md5, int totalSize);
    bool otaBluetooth(char* md5, int totalSize);


private :
    // internal functions, without checks

};

#endif
