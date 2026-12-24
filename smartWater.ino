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

// to check on lora packets
#include <Base64.h>

#include "aRobot.h"

#include <cstdint>

#include "main.h"
#include "testFunctions.h"
#include "utils.h"
#include "commands.h"
#include "arTimers.h"

#define BATTERY_SAFETY 1                  // 1: stay in deep sleep for a day when the battery is below 3.6 V
#define MONITORING_TRANSMIT_DELAY_SECS 60 // seconds between two transmissions; 60 is for tests, use 600 in the field
#define INITIAL_WAIT_TIME 10000           // time to connect over Bluetooth after a reset (ms); 30000 is more comfortable
#define MELODY_AT_SETUP 0                 // 1: play a melody after a reset
#define LEDS_AT_SETUP 1                   // 1: blink the LED strip after a reset

#define ATLAS_POR_TIME 100

ARobot ar;
ArTimers timers;
Params params;

// watchdog
#include "esp_system.h"
hw_timer_t* watchdogTimer = NULL;

// bluetooth communication
char btBuffer[512];
char btAvailable = false;

// startup tasks (leds and buzzer)
TaskHandle_t ledBlinkTaskHandle = NULL;
TaskHandle_t melodyTaskHandle = NULL;
volatile bool ledBlinkTaskRunning = false;
volatile bool melodyTaskRunning = false;

typedef enum
    {
        SETUP_MODE,
        TEST_MODE,
        MONITORING_MODE,
    }
    Mode;


volatile Mode mode = SETUP_MODE;
volatile bool modeChanged = false;
volatile bool manualMonitoring = false;
volatile bool feedWatchdog = false;

// Measurements made
volatile float mTemperature = 0;
volatile float mOxygen = 0;
volatile float mConductivity = 0;
volatile float mPH = 0;
volatile float mTurbidity = 0;
volatile float mBattery = 0;
volatile float mInternalTemperature = 0;
volatile float mInternalHumidity = 0;


// use a lambda function to handle bluetooth messages
std::function<void(char*)> btHandler = [](char* buffer)
{
    // copy buffer, as strtok will modify it
    char buffer2[256];
    memcpy(buffer2, buffer, strlen(buffer)+1);

    char delims[] = {' ', '\n', '\r', 0};
    char* tok = strtok (buffer2, delims);

    if (tok != NULL)
    {
        if (mode == TEST_MODE)
        {
            // switch to behavior mode
            if (strcmp(tok, "start") == 0)
            {
                manualMonitoring = true;
                modeChanged = true;
                mode = MONITORING_MODE;
            }
            // hand over to test functions
            else
            {
                testFunctionsBluetoothHandler(buffer);
            }
        }
        else
        {
            // switch to test mode
            if (strcmp(tok, "menu") == 0)
            {
                mode = TEST_MODE;

                // stop and terminate advertising tasks
                while (ledBlinkTaskRunning || melodyTaskRunning)
                    delay(100);

                if (ledBlinkTaskHandle)
                    {
                        vTaskDelete(ledBlinkTaskHandle);
                        ar.disable(AR_VPOWER);
                    }

                if (melodyTaskHandle)
                    {
                        vTaskDelete(melodyTaskHandle);
#if (PCB_VERSION >= 42 && PCB_MOD_I2C != 1)
                        ar.disable(AR_BUZZER);
#endif
                    }

                ledBlinkTaskHandle = NULL;
                melodyTaskHandle = NULL;

                // hand over
                testFunctionsBluetoothHandler(buffer);
            }
            // process commands
            else
            {
                memcpy(btBuffer, buffer, strlen(buffer) + 1);
                btAvailable = true;
            }
        }
    }
};

void ARDUINO_ISR_ATTR resetRobot()
{
    esp_restart();
}

void ledBlinkTask (void * parameter)
{
    ledBlinkTaskRunning = true;

    long t = millis();
    while ((mode == SETUP_MODE) && (millis() - t < INITIAL_WAIT_TIME))
        {
            ar.ledstrip.setAll(Ledstrip::Rgbb(0, 255, 0, 31));
            delay(600);
            ar.ledstrip.setAll(Ledstrip::Rgbb(0, 0, 0, 31));
            delay(100);
        }

    // wait to be terminated...
    ledBlinkTaskRunning = false;
    while (1) delay(100);
}

void melodyTask (void * parameter)
{
    melodyTaskRunning = true;

    // NOTE_C4, NOTE_G3, NOTE_G3, NOTE_A3, NOTE_G3, 0, NOTE_B3, NOTE_C4
    // 4, 8, 8, 4, 4, 4, 4, 4

    int melody[] = {
        NOTE_E5, NOTE_E5, 0, NOTE_E5, 0, NOTE_C5, NOTE_E5, 0, NOTE_G5, 0, NOTE_G4
    };

    // durations: 4 = quarter note, 8 = eighth note, etc...
    int noteDurations[] = {
        8, 8, 8, 8, 8, 8, 8, 8, 4, 4, 4
    };

    for (int i = 0; i < sizeof(melody) / sizeof(int); i++)
        {
            int duration = 1000 / noteDurations[i];
            tone(AR_BUZZER_PWM, melody[i], duration);

            int pauseBetweenNotes = duration * 1.30;
            delay(pauseBetweenNotes);

            noTone(AR_BUZZER_PWM);
        }

    // wait to be terminated...
    melodyTaskRunning = false;
    while (1) delay(100);
}

void setup()
{
    // init watchdog
    watchdogTimer = timerBegin(0, 80, true);                  //timer 0, div 80
    timerAttachInterrupt(watchdogTimer, &resetRobot, true);  //attach callback
    timerAlarmWrite(watchdogTimer, 120 * 1000 * 1000L, false); //set time in us
    timerAlarmEnable(watchdogTimer);                          //enable interrupt

    // init robot API
    ar.begin();

    auto wakeupReason = ar.getWakeupReason();
#ifdef AR_DEBUG
    ar.println("Wake up reason " + String((int)wakeupReason));
    ar.println("Starting...");
#endif

    if (wakeupReason == ESP_SLEEP_WAKEUP_TIMER)
    {
#ifdef AR_DEBUG
        ar.println("Wakeup caused by RTC");
#endif

#if (BATTERY_SAFETY == 1)
        // check battery levels
        ar.enable(AR_BATSENSE);

        float vbat;
        for (int i = 0; i < 3; i++)
            vbat = ar.battery.read();

#ifdef AR_DEBUG
        Serial.println("> Safety check: battery = " + String(vbat) + "V");
#endif
        ar.disableAllDevices();

        // if battery is too low, remain in deep sleep for 24h
        if (vbat < 3.6)
            {
#ifdef AR_DEBUG
        Serial.println("> Battery below critical level, remaining in deep sleep.");
#endif
                timerAlarmDisable(watchdogTimer);
                timerStop(watchdogTimer);
                ar.deepSleep(3600 * 24 * 1000L);
            }
#endif

        time_t tnow;
        char strftime_buf[64];
        struct tm timeinfo;

        time(&tnow);

        localtime_r(&tnow, &timeinfo);
        strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
        printf("ESP32 time: %s\n", asctime(&timeinfo));

        ar.setDeepSleepDataPointer(0);
        timers.restoreState(1); // use timer 1
        ar.getDeepSleepData(&params, sizeof(params));

        mode = MONITORING_MODE;
    }
    else
    {
#ifdef AR_DEBUG
        ar.printf("Wakeup was not caused by deep sleep: %d\n",wakeupReason);
#endif

        // set up function as callback which will handle all the work
        ar.setBluetoothTerminalCallback(btHandler);
        ar.beginBluetoothTerminal();

        // set time for first boot
        struct tm tm = {0};
        tm.tm_year = 2022-1900;
        tm.tm_mon = 1;
        tm.tm_mday = 1;
        tm.tm_hour = 0;
        tm.tm_min = 0;
        tm.tm_sec = 0;
        time_t myTime = mktime(&tm);
        struct timeval now = { .tv_sec = myTime };
        settimeofday(&now, NULL);
        printf("Time set to : %s", asctime(&tm));

        // advertise first boot with leds
        if (LEDS_AT_SETUP)
        {
            ar.enable(AR_VPOWER);
            xTaskCreate(ledBlinkTask, "ledBlink", 2000, NULL, 0, &ledBlinkTaskHandle);
        }

        // advertise first boot with a buzzer
        if (MELODY_AT_SETUP)
        {
#if (PCB_VERSION >= 42 && PCB_MOD_I2C != 1)
            ar.enable(AR_BUZZER);
#endif
            xTaskCreate(melodyTask, "melody", 2000, NULL, 0, &melodyTaskHandle);
        }

        // wait a little while, allow user to interact
        ar.println("Boot delay, waiting for optional user control...");

        auto t = millis();
        while ((mode == SETUP_MODE) && (millis() - t < INITIAL_WAIT_TIME))
            {
                delay(1000);
            }

        // no user interaction, disable all devices and jump to monitoring
        if (mode == SETUP_MODE)
            {
                // stop and terminate advertising tasks
                while (ledBlinkTaskRunning || melodyTaskRunning)
                    delay(100);

                if (ledBlinkTaskHandle)
                    {
                        vTaskDelete(ledBlinkTaskHandle);
                        ar.disable(AR_VPOWER);
                    }

                if (melodyTaskHandle)
                    {
                        vTaskDelete(melodyTaskHandle);
#if (PCB_VERSION >= 42 && PCB_MOD_I2C != 1)
                        ar.disable(AR_BUZZER);
#endif
                    }

                ledBlinkTaskHandle = NULL;
                melodyTaskHandle = NULL;

                mode = MONITORING_MODE;
                modeChanged = true;
            }
    }
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Behavior monitoring
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void loop()
{
    // hand over control to test functions if needed
    if (mode == TEST_MODE)
    {
        testFunctionsLoop();
        return;
    }
    // behavior loop
    else if (mode == MONITORING_MODE)
    {
        if (modeChanged)
        {
            monitoringSetup();
            modeChanged = false;
        }

        monitoringLoop();
    }
}

extern volatile int debugvar;

void monitoringSendStatus()
{
    String tmp;
    tmp += "Transmit timer      " + String((int)timers.isRunning(params.timerTransmitId)) + "\n";
    tmp += "Sleep enabled       " + String((int)params.sleepEnabled) + "\n";
    tmp += "Transmission period " + String((int)(timers.getPeriod(params.timerTransmitId))) + "\n";

    if (timers.isRunning(params.timerTransmitId))
        {
        tmp += "Remaining time to transmit " + String((unsigned long)(timers.remaining(params.timerTransmitId))) + "\n";
        tmp += " interrupted = " + String((int)timers.interrupted) + "\n";
        tmp += " debugvar = " + String((int)debugvar) + "\n";
        tmp += " hw timer remain = " + String(timers.debugRemain()) + "\n";
        }
    ar.print(tmp);
}

void readSensors()
{
    // turn on sensor board
    ar.enable(AR_SENSORBOARD);

    // temperature
    ar.enable(AR_TEMPERATURE);
    ar.lightSleep(ATLAS_POR_TIME);
    ar.temperature.activate();
    delay(10);
    ar.temperature.setLed(false);
    delay(10);
    for (int i = 0; i < 4; i++)
        {
            mTemperature = ar.temperature.sampleAndRead(!manualMonitoring);
        }
    ar.disable(AR_TEMPERATURE);

    // pH
    ar.enable(AR_PH);
    ar.lightSleep(ATLAS_POR_TIME);
    ar.pH.activate();
    delay(10);
    ar.pH.setLed(false);
    delay(10);

    ar.pH.setTemperatureCompensation(mTemperature);

    // pH takes a long time to stabilize... wait.
    ar.lightSleep(20000);

    for (int i = 0; i < 5; i++)
        {
            mPH = ar.pH.sampleAndRead(!manualMonitoring);
        }

    ar.disable(AR_PH);

    // grab oxygen levels
    ar.enable(AR_OXYGEN);
    ar.lightSleep(ATLAS_POR_TIME);
    ar.oxygen.activate();
    delay(10);
    ar.oxygen.setLed(false);
    delay(10);
    ar.oxygen.setTemperatureCompensation(mTemperature);

    ar.lightSleep(5000);

    for (int i = 0; i < 5; i++)
        {
            mOxygen = ar.oxygen.sampleAndRead(!manualMonitoring);
        }

    ar.disable(AR_OXYGEN);

    // conductivity
    ar.enable(AR_CONDUCTIVITY);
    ar.lightSleep(ATLAS_POR_TIME);
    ar.conductivity.activate();
    delay(10);
    ar.conductivity.setLed(false);
    delay(10);
    ar.conductivity.setTemperatureCompensation(mTemperature);

    ar.lightSleep(5000);

    for (int i = 0; i < 5; i++)
        {
            mConductivity = ar.conductivity.sampleAndRead(!manualMonitoring);
        }

    ar.disable(AR_CONDUCTIVITY);

    // turbidity, auto handling its power
    ar.enable(AR_TURBIDITY);
    ar.turbidity.begin();
    for (int i = 0; i < 3; i++)
        {
            mTurbidity = ar.turbidity.read();
        }

    // turn off whole sensor board
    ar.disable(AR_SENSORBOARD);

    // battery
    ar.enable(AR_BATSENSE);
    ar.battery.begin();
    for (int i = 0; i < 3; i++)
        {
            mBattery = ar.battery.read();
        }
    ar.disable(AR_BATSENSE);

    // internal humidity & temperature
    ar.enable(AR_HT);
    ar.ht.begin();

    // sample
    for (int i = 0; i < 3; i++)
        {
            ar.ht.sample();
            mInternalHumidity = ar.ht.readHumidity();
            mInternalTemperature = ar.ht.readTemperature();
        }
    ar.disable(AR_HT);

    #ifdef AR_DEBUG
    ar.println("Measurements:");
    ar.println("mTemperature = " + String(mTemperature));
    ar.println("mPH = " + String(mPH));
    ar.println("mOxygen = " + String(mOxygen));
    ar.println("mConductivity = " + String(mConductivity));
    ar.println("mTurbidity = " + String(mTurbidity));
    ar.println("mBattery = " + String(mBattery));
    ar.println("mInternalTemperature = " + String(mInternalTemperature));
    ar.println("mInternalHumidity = " + String(mInternalHumidity));
    #endif
}

// encode measurements
int encodeData(unsigned char* buffer)
{
    // encode packet
    // turbidity : 12 bits
    // temp : 12 bits
    // do2 : 12bits
    // ec : 12bits
    // ph : 12bits
    // bat : 12bits
    // internal T : 12bits
    // internal H : 12bits
    float tmp;

    // quantize measurements to be transmitted
    tmp = mTurbidity;
    tmp = tmp * 4095.0 / 3.33;
    if (tmp > 4095.0) tmp = 4095.0;
    uint16_t qturbidity = (uint16_t) tmp;

    tmp = mTemperature;
    tmp = tmp * 4095.0 / 40.0;
    if (tmp > 4095.0) tmp = 4095.0;
    if (tmp < 0.0) tmp = 0.0;
    uint16_t qtemp = (uint16_t) tmp;

    tmp = mConductivity;
    tmp = tmp * 4095.0 / 2048.0;
    if (tmp > 4095.0) tmp = 4095.0;
    uint16_t qec = (uint16_t) tmp;

    tmp = mPH;
    tmp = tmp * 4095.0 / 15.0;
    if (tmp > 4095.0) tmp = 4095.0;
    uint16_t qph = (uint16_t) tmp;

    tmp = mOxygen;
    tmp = tmp * 4095.0 / 100.0;
    if (tmp > 4095.0) tmp = 4095.0;
    uint16_t qdo2 = (uint16_t) tmp;

    tmp = mBattery;
    tmp = tmp * 4095.0 / 8.5;
    if (tmp > 4095.0) tmp = 4095.0;
    uint16_t qbat = (uint16_t) tmp;

    tmp = mInternalTemperature;
    tmp = tmp * 4095.0 / 80.0;
    if (tmp > 4095.0) tmp = 4095.0;
    if (tmp < 0.0) tmp = 0.0;
    uint16_t qit = (uint16_t) tmp;

    tmp = mInternalHumidity;
    tmp = tmp * 4095.0 / 100.0;
    if (tmp > 4095.0) tmp = 4095.0;
    uint16_t qih = (uint16_t) tmp;


#ifdef AR_DEBUG
    ar.println("Encoded data:");
    ar.println("qturbidity = " + String(qturbidity));
    ar.println("qtemp = " + String(qtemp) + " " + mTemperature);
    ar.println("qec = " + String(qec));
    ar.println("qph = " + String(qph));
    ar.println("qdo2 = " + String(qdo2));
    ar.println("qbat = " + String(qbat));
    ar.println("qi temperature = " + String(qit));
    ar.println("qi humidity = " + String(qih));
#endif

    // put all into one big buffer (12 bits per values)
    buffer[0] = (qturbidity & 0xFF0) >> 4;
    buffer[1] = (qturbidity & 0x00F) | ((qtemp & 0xF00) >> 4);
    buffer[2] = (qtemp & 0xFF);

    buffer[3] = (qec & 0xFF0) >> 4;
    buffer[4] = (qec & 0x00F) | ((qph & 0xF00) >> 4);
    buffer[5] = (qph & 0xFF);

    buffer[6] = (qdo2 & 0xFF0) >> 4;
    buffer[7] = (qdo2 & 0x00F) | ((qbat & 0xF00) >> 4);
    buffer[8] = (qbat & 0xFF);

    buffer[9] = (qit & 0xFF0) >> 4;
    buffer[10] = (qit & 0x00F) | ((qih & 0xF00) >> 4);
    buffer[11] = (qih & 0xFF);

#ifdef AR_DEBUG
    ar.println("Lora bytes (hex):");
    for (int i = 0; i < 12; i++)
    {
        ar.print(buffer[i], HEX);
        ar.print(" ");
    }
    ar.println();

    char buffer2[12];
    for (int i = 0; i < 12; i++)
        buffer2[i] = buffer[i];

    char encoded[32];
    memset(encoded, 0, sizeof(encoded));

    // note input is consumed in this step: it will be empty afterwards
    Base64.encode(encoded, buffer2, 12);

    ar.println("Lora base64:" + String(encoded));
#endif

    return 12;
}

void monitoringTransmitData(int id, void *user)
{
    readSensors();

    // encode data
    unsigned char buffer[16];
    int size = encodeData(buffer);

    // send the stuff over lorawan
    ar.enable(AR_LORA);
    delay(50);
    ar.lorawan.begin();

    bool success = ar.lorawan.send(buffer, size);

    // when a transmission fails, the next one follows in the next period
    ar.lorawan.end();

    ar.disable(AR_LORA);
}

void monitoringSetup()
{
    // join lorawan gateway
    ar.enable(AR_LORA);

    ar.lorawan.begin(false);

    ar.println("Lorawan joining with gateway");

    bool joined = ar.lorawan.join();

    ar.disable(AR_LORA);

    if (joined)
    {
        delay(100);
        ar.println("Lorawan joined.");
        delay(1000);

        ar.lorawan.end();

        // set up timers
        timers.begin(1); // use timer 1
        params.timerTransmitId = timers.allocate();
        timers.start(params.timerTransmitId, true, MONITORING_TRANSMIT_DELAY_SECS, monitoringTransmitData, 0, true);

        if (manualMonitoring)
        {
            timers.stop(params.timerTransmitId);
            params.sleepEnabled = false;
        }
        else
        {
            ar.println("No user interaction, enabling sleep mode.");
            params.sleepEnabled = true;
        }
        ar.println("Monitoring behavior started");
    }
    // failed to join, return to menu and reset if user does not take over
    else
    {
        ar.println("Lorawan join failed.");

        mode = TEST_MODE;
        testmode = TESTMODE_MAIN_MENU;
        testmodeChanged = true;
        feedWatchdog = false;
    }
    delay(3000);
}

void monitoringLoop()
{
    // reset watchdog timer (feed watchdog)
    timerWrite(watchdogTimer, 0);

    // check for new commands over bluetooth
    if (btAvailable)
    {
        processCommands(btBuffer);
        btAvailable = false;
    }

    // execute timers as needed
    timers.update();

    if (params.sleepEnabled)
    {
        ar.setDeepSleepDataPointer(0);
        timers.saveState();
        ar.setDeepSleepData(&params, sizeof(Params));

        timerAlarmDisable(watchdogTimer);

        // determine next wake up time
        int64_t delay = (int64_t) timers.getNextTriggerTime() - timers.getTime();

        // ensure next wake up time is reasonable
        if (delay > 0 && delay < 3600 * 24)
        {
            ar.deepSleep(delay * 1000L);
        }
    }

    delay(200);
}


// PAYLOAD DECODING...
// JS code kept for reference here, not compiled
#if 0

function Decode(port, bytes)
{
    var b = bytes;

    var version = 0;

    if (typeof variables.version !== 'undefined' && variables.version !== null)
        {
            version = variables.version;
        }

    if (version >= 40)
        {
            var qturbidity = (b[0] << 4) | (b[1] & 0x00F);
            var qtemp = ((b[1] & 0x0F0) << 4) | b[2];

            var qec = (b[3] << 4) | (b[4] & 0x00F);
            var qph = ((b[4] & 0x0F0) << 4) | b[5];

            var qdo2 = (b[6] << 4) | (b[7] & 0x00F);
            var qbat = ((b[7] & 0x0F0) << 4) | b[8];

            var qit = (b[9] << 4) | (b[10] & 0x00F);
            var qih = ((b[10] & 0x0F0) << 4) | b[11];

            var turbidity = parseFloat( (qturbidity/4095.*3.33).toFixed(3));
            var temp = parseFloat( (qtemp/4095.*40.).toFixed(3));
            var ec = parseFloat( (qec/4095.*2048.).toFixed(3));
            var ph = parseFloat( (qph/4095.*15.).toFixed(3));
            var do2 = parseFloat( (qdo2/4095.*100.).toFixed(3));
            var bat = parseFloat( (qbat/4095.*8.5).toFixed(3));
            var it = parseFloat( (qit/4095.*80.).toFixed(3));
            var ih = parseFloat( (qih/4095.*100.).toFixed(3));

            // Timestamp missing in Integration (patched):
            var d = new Date();
            d = d.toISOString();
            // Compose sensor object:
            return {
                "decoder_timestamp": d,
                "turbidity": turbidity,
                "temperature": temp,
                "conductivity": ec,
                "pH": ph,
                "dissolved_oxygen": do2,
                "battery": bat
                "internal_temperature": it
                "internal_humidity": ih
            };
        }
    // packet decoder for versions < 40
    else
        {
            var qbat = (b[1] << 8 | b[0]) & 0x3FF;
            var qdo2 = ((b[2] << 8 | b[1]) >> 2) & 0x3FF;
            var qph = ((b[3] << 8 | b[2]) >> 4) & 0x3FF;
            var qec = ((b[4] << 8 | b[3]) >> 6) & 0x3FF;
            var qtemp = ((b[6] << 8 | b[5])) & 0x3FF;
            var qturbidity = ((b[7] << 8 | b[6]) >> 2) & 0x3FF;

            var turbidity = parseFloat( (qturbidity/1023.0*4096.0).toFixed(3));
            var temp = parseFloat( (qtemp/1023.0*40.0).toFixed(3));
            var ec = parseFloat( (qec/1023.*2048.0).toFixed(3));
            var ph = parseFloat( (qph/1023.*15.).toFixed(3));
            var do2 = parseFloat( (qdo2/1023.*100.).toFixed(3));
            var bat = parseFloat( (qbat/1023.*5.).toFixed(3));

            // Timestamp missing in Integration (patched):
            var d = new Date();
            d = d.toISOString();
            // Compose sensor object:
            return {
                "decoder_timestamp": d,
                "turbidity": turbidity,
                "temperature": temp,
                "conductivity": ec,
                "pH": ph,
                "dissolved_oxygen": do2,
                "battery": bat
            };
        }
}

#endif
