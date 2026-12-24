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


#define INCLUDE_xTaskGetHandle 1

#include "aRobot.h"

// secret keys
#include "secret.h"

#include <Update.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <driver/rtc_io.h>
#include <driver/gpio.h>
#include "esp_bt_main.h"
#include "esp_bt_device.h"

#include "SPIFFS.h"


RTC_DATA_ATTR char ARobot::rtcRam[AR_MAX_RTC_RAM];
RTC_DATA_ATTR int ARobot::id;
RTC_DATA_ATTR bool ARobot::wasInDeepSleep = false;

// allows members of aRobot to call superclass functions
extern ARobot ar;

#include <SPI.h>

// ----------------------------------------------------------------------------

void ARobot::begin()
{
#ifdef AR_DEBUG
    // enable all error messages
    esp_log_level_set("*", ESP_LOG_VERBOSE);
#else
    // disable all error messages
    esp_log_level_set("*", ESP_LOG_NONE);
#endif

    // check wakeup cause
    // a variable kept during deep sleep tells whether the robot was asleep
    if (wasInDeepSleep)
    {
        wakeupReason = ESP_SLEEP_WAKEUP_TIMER;
    }
    else
    {
        wakeupReason = ESP_SLEEP_WAKEUP_UNDEFINED;
        this->id = getId();
    }

    wasInDeepSleep = false;

    // the modem is not used: its serial port gives debug messages
    Serial.begin(115200);

    loopTaskHandle = xTaskGetCurrentTaskHandle();

    // init i2c
    Wire.begin();
    Wire.setClock(100000);

    //configure gpio expander
    expander.attach(Wire);
    expander.setDeviceAddress(EXPANDER_ADDRESS);
    expander.begin();
    for (int i = 0; i < 16; i++)
        {
            expanderPinStates[i] = 0;
        }

    // configure sensorBoard
    sensorBoard.attach(Wire);
    sensorBoard.setDeviceAddress(SENSORBOARD_ADDRESS);
    for (int i = 0; i < 8; i++)
        {
            sensorBoardPinStates[i] = 0;
        }

    // ledstrip (place here so that SPI bitbanged pins are initialized)
    ledstrip.begin();
    ledstrip.off();

    // disable remaining devices
    pinMode(AR_BUZZER_PWM, OUTPUT);
    digitalWrite(AR_BUZZER_PWM, LOW);

    pinMode(AR_LORA_RST_PIN, OUTPUT);
    digitalWrite(AR_LORA_RST_PIN, LOW);
}

void ARobot::reset()
{
    // reset expander (depends on solder jumper 3)
    pinMode(AR_RESET_CTRL, OUTPUT);
    digitalWrite(AR_RESET_CTRL, HIGH);
    delay(1);
    pinMode(AR_RESET_CTRL, INPUT);

    // disable all radios
    SerialBT.end();
    esp_wifi_stop();

    ESP.restart();
}

int ARobot::getId()
{
    int id = 1;

    // get ID number from spiffs
    bool foundId = false;
    if (!SPIFFS.begin(true))
    {
        println("An Error has occurred while mounting SPIFFS");
    }
    else
    {
        File f;
        if (!SPIFFS.exists("/id.txt"))
        {
            println("id.txt file does not exist");
        }
        else
        {
            f = SPIFFS.open("/id.txt", FILE_READ);

            if (!f)
            {
                println("There was an error opening the id.txt file for reading");
            }
            else
            {
                if(f.available())
                {
                    auto line =  f.readStringUntil('\n');
                    id = atoi(line.c_str());
                    char tmp[32];
                    sprintf(tmp, "Robot ID %03d", id);
                    println(tmp);
                    foundId = true;
                }
                f.close();
            }
        }
    }
    if (!foundId)
    {
        Serial.println("No ID set, falling back on ID 001.");
    }

    return id;
}

void ARobot::setId(int newId)
{
    // overwrite existing data...
    this->id = newId;

    if (!SPIFFS.begin(true))
    {
        println("An Error has occurred while mounting SPIFFS");
    }
    else
    {
        File f;
        f = SPIFFS.open("/id.txt", FILE_WRITE);

        if (!f)
        {
            println("There was an error opening the id.txt file for writing");
        }
        else
        {
            f.println(newId);
            f.close();
        }
    }
}

// check power status
bool ARobot::enabled(Device d)
{
    return expanderPinStates[d];
}

bool ARobot::enabled(DeviceSensorBoard d)
{
    return sensorBoardPinStates[d];
}

// turn on or off power
void ARobot::disableAllDevices()
{
    ledstrip.off();

    // disable expander devices
#ifdef AR_DEBUG
    Serial.println("Disabling all devices (output = low)");
#endif
    if (expander.digitalWrite(0x0000))
        {
            for (int i = 0; i < 16; i++)
                {
                    expanderPinStates[i] = 0;
                }
            for (int i = 0; i < 8; i++)
                {
                    sensorBoardPinStates[i] = 0;
                }
        }

#ifdef AR_DEBUG
    else
        {
            Serial.println("Error: at disabling all devices, setting output low failed.");
        }
#endif
    delay(10);

    // disable buzzer
    pinMode(AR_BUZZER_PWM, OUTPUT);
    digitalWrite(AR_BUZZER_PWM, LOW);

    pinMode(AR_LORA_RST_PIN, OUTPUT);
    digitalWrite(AR_LORA_RST_PIN, LOW);
}

void ARobot::enable(Device d)
{
    if (!enabled(d))
    {
#if (PCB_VERSION == 41 || PCB_MOD_I2C == 1)
        // first disable I2C device lines
        if (d != AR_I2C) ar.disable(AR_I2C);
#endif

#ifdef AR_DEBUG
        Serial.println("Enabling device " +String((int) d));
#endif
        if (expander.digitalWrite(d, HIGH))
            {
                expanderPinStates[d] = 1;
            }
#ifdef AR_DEBUG
        else
            {
                Serial.println("Error: at enable device "+ String((int)d) +", setting pinmode failed.");
            }
#endif

#if (PCB_VERSION == 41 || PCB_MOD_I2C == 1)
        if (d != AR_I2C) ar.enable(AR_I2C);
#endif

        if (d == AR_SENSORBOARD)
            {
                // reset driver internal state
                if (sensorBoard.begin())
                    {
                        for (int i = 0; i < 8; i++)
                            sensorBoardPinStates[i] = 0;
                    }
#ifdef AR_DEBUG
                else
                    {
                        Serial.println("Error: at setting up sensorBoard.");
                    }
#endif
            }
        delay(10);
    }
}

void ARobot::enable(DeviceSensorBoard d)
{
    if (!enabled(d))
    {
#ifdef AR_DEBUG
        Serial.println("Enabling sensorBoard device " +String((int) d));
#endif
        // first disable I2C
        if (d != AR_SBI2C)
            {
                disable(AR_SBI2C);
            }

        if (sensorBoard.digitalWrite(d, HIGH))
            {
                sensorBoardPinStates[d] = 1;
            }
#ifdef AR_DEBUG
        else
            {
                Serial.println("Error: at enable sensorBoard device "+ String((int)d) +", setting pinmode failed.");
            }
#endif

        // enable I2C
        if (d != AR_SBI2C)
            {
                enable(AR_SBI2C);
            }

        delay(10);
    }
}

void ARobot::disable(Device d)
{
    if (enabled(d))
        {
#ifdef AR_DEBUG
            Serial.println("Disabling device " +String((int) d));
#endif

            if (expander.digitalWrite(d, LOW))
                {
                    expanderPinStates[d] = 0;

                    if (d == AR_SENSORBOARD)
                        {
                            for (int i = 0; i < 8; i++)
                                {
                                    sensorBoardPinStates[i] = 0;
                                }
                        }
                }
#ifdef AR_DEBUG
            else
                {
                    Serial.println("Error: at disable device "+ String((int)d) +", setting pinmode failed.");
                }
#endif
            delay(10);
        }
}

void ARobot::disable(DeviceSensorBoard d)
{
    if (enabled(d))
    {
#ifdef AR_DEBUG
        Serial.println("Disabling sensorBoard device " +String((int) d));
#endif
        if (sensorBoard.digitalWrite(d, LOW))
            {
                sensorBoardPinStates[d] = 0;
            }
#ifdef AR_DEBUG
        else
            {
                Serial.println("Error: at disable device "+ String((int)d) +", setting pinmode failed.");
            }
#endif
        delay(10);
    }
}

void ARobot::setBluetoothTerminalCallback(std::function<void(char*)> f)
{
    bluetoothTerminalCallback = f;
}

void ARobot::beginBluetoothTerminal()
{
    // build bluetooth name of the robot
    memset(btName, 0, sizeof(btName));
    sprintf(btName, "SmartWater_%03d", id);
    SerialBT.begin(btName);

    xTaskCreate(
        arBluetoothTerminalTask,          /* Task function. */
        "bluetoothTerminal",              /* String with name of task. */
        20000,                            /* Stack size in words. */
        this,                             /* Parameter passed as input of the task */
        1,                                /* Priority of the task. */
        &bluetoothTerminalHandle);        /* Task handle. */
}

void ARobot::endBluetoothTerminal()
{
    vTaskDelete(bluetoothTerminalHandle);
}

size_t ARobot::write(uint8_t c)
{
    Serial.write(c);
    if (esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_ENABLED )
        {
            SerialBT.write(c);
        }
    return 1;
}

size_t ARobot::write(const uint8_t *buffer, size_t size)
{
    Serial.write(buffer, size);
    if (esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_ENABLED )
        {
            SerialBT.write(buffer, size);
            delay(5);
        }
    return size;
}

esp_sleep_wakeup_cause_t ARobot::getWakeupReason()
{
    return wakeupReason;
}

void ARobot::setDeepSleepData(void* data, int size)
{
    // max 8k of RTC ram to save data during deep sleep
    if (size > sizeof(rtcRam) - rtcRamPos)
    {
        size = sizeof(rtcRam) - rtcRamPos;
    }

    memcpy(rtcRam + rtcRamPos, data, size);
    rtcRamPos += size;
}

void ARobot::getDeepSleepData(void* data, int size)
{
    // max 8k of RTC ram to save data during deep sleep
    if (size > sizeof(rtcRam) - rtcRamPos)
    {
        size = sizeof(rtcRam) - rtcRamPos;
    }

    memcpy(data, rtcRam + rtcRamPos, size);
    rtcRamPos += size;
}

void ARobot::setDeepSleepDataPointer(int pos)
{
    rtcRamPos = pos;
}

void ARobot::lightSleep(uint64_t msec)
{
        // wakeup with internal timer
        esp_sleep_enable_timer_wakeup(msec * ((uint64_t)1000));
        esp_light_sleep_start();
        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
}

void ARobot::deepSleep(uint64_t msec)
{
    // disable all power rails driven by gpio expander pins
    disableAllDevices();


    gpio_deep_sleep_hold_en(); // keeps the reset pin of the radio low, which saves 20 uA

    // wakeup with internal timer
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    esp_sleep_enable_timer_wakeup(msec * ((uint64_t)1000));

    wasInDeepSleep = true;

    esp_deep_sleep_start();
}

void arBluetoothTerminalTask (void * parameter)
{
    // get ar ptr
    ARobot* ar = (ARobot*)parameter;

    while(1)
    {
        // incoming data
        if (ar->SerialBT.available())
        {
            // record msg
            char buffer[256];
            int bufferSize = 0;
            auto start = millis();
            while (ar->SerialBT.available() && (millis() - start < 1000))
            {
                char c = ar->SerialBT.read();
                if (c != 0 && c != '\n' && c!= '\r')
                {
                    buffer[bufferSize++] = c;

                    if (bufferSize >= 255)
                    {
                        bufferSize = 255;
                        buffer[bufferSize] = 0;
                        break;
                    }
                }
                else
                {
                    buffer[bufferSize] = 0;
                    break;
                }

                if (!ar->SerialBT.available())
                    delay(50);
                else
                    delay(1);
            }

            // received message did not include a terminating character, just discard
            if (buffer[bufferSize] != 0)
                continue;

            // parse received message
            char buffer2[256]; // a temp buffer is required as strtok will modify it
            memcpy(buffer2, buffer, strlen(buffer)+1);

            char delims[] = {' ', '\n', '\r', 0};
            char* tok = strtok (buffer2, delims);
            if (tok != NULL)
            {

                // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                // hello
                // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                if (strcmp(tok, "hello") == 0)
                {
                    ar->SerialBT.println("hello to you !");
                }

                else if (strcmp (tok, "ota") == 0)
                {
                    tok = strtok(NULL, delims);

                    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                    // ota bluetooth
                    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                    if (strcmp (tok, "bluetooth") == 0)
                    {
                        char* md5 = strtok(NULL, delims);
                        int totalSize = atoi(strtok(NULL, delims));

                        vTaskSuspend(ar->loopTaskHandle);
                        ar->otaBluetooth(md5, totalSize);
                        vTaskResume(ar->loopTaskHandle);

                        // returned from OTA, put front in red
                        ar->enable(AR_VPOWER);
                        ar->ledstrip.setAll(Ledstrip::Rgbb(255, 0, 0, 31));
                    }

                    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                    // ota wifi
                    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                    if (strcmp (tok, "wifi") == 0)
                    {
                        char* wifiSsid = strtok(NULL, delims);
                        char* wifiPass = strtok(NULL, delims);
                        char* url = strtok(NULL, delims);
                        char* md5 = strtok(NULL, delims);
                        int totalSize = atoi(strtok(NULL, delims));

                        vTaskSuspend(ar->loopTaskHandle);
                        ar->otaWifi(wifiSsid, wifiPass, url, md5, totalSize);
                        vTaskResume(ar->loopTaskHandle);

                        // returned from OTA, put front in red
                        ar->enable(AR_VPOWER);
                        ar->ledstrip.setAll(Ledstrip::Rgbb(255, 0, 0, 31));
                    }
                }
                // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                // pass to user callback
                // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                else
                {
                    if (ar->bluetoothTerminalCallback)
                    {
                        // pass buffer to user callback
                        ar->bluetoothTerminalCallback(buffer);
                    }
                }

            } // if tok != NULL
        } // if SerialBT.available
        delay(100);
    } // while (1)
}


bool ARobot::otaWifi(char* wifiSsid, char* wifiPass, char* url, char* md5, int totalSize)
{

#ifdef AR_DEBUG
    Serial.println("OTA wifi " + String(wifiSsid) + " " + String(wifiPass) + " " + String(totalSize)+ " bytes");
#endif


    uint8_t buff[512] = { 0 };

    if (!enabled(AR_VPOWER))
        enable(AR_VPOWER);

    ledstrip.setAll(Ledstrip::Rgbb(128, 128, 0, 31));

    // we need to shutdown bluetooth to connect to wifi
    // not enough ram to run both stacks simultaneously...
    SerialBT.end();

#ifdef AR_DEBUG
    Serial.println("Disconnected bt");
#endif


    // init wifi
    WiFi.begin(wifiSsid, wifiPass);
    while (WiFi.status() != WL_CONNECTED)
    {
#ifdef AR_DEBUG
    Serial.println(".");
#endif
        delay(500);
    }

#ifdef AR_DEBUG
    Serial.println("Connected to wifi");
#endif


    HTTPClient http;

    http.begin(url);
    int httpCode = http.GET();

    int downloaded = 0;
    WiFiClient* stream; // has te be declared here to comply with goto rules...

    if (httpCode <= 0 || httpCode != HTTP_CODE_OK)
        goto otaWifiFailed;

    // get length of document (is -1 when Server sends no Content-Length header)
    totalSize = http.getSize();

    // get tcp stream
    stream = http.getStreamPtr();

    if (!Update.begin(totalSize, U_FLASH))
        goto otaWifiFailed;

    Update.setMD5(md5);

#ifdef AR_DEBUG
    Serial.println("OTA started...");
#endif


    // read all data from server
    while (!Update.isFinished())
    {
        // connection lost
        if (!http.connected())
        {
            goto otaWifiFailed;
        }

        // get available data size
        int size = stream->available();

        if (size > 0)
        {
            // read up to 128 byte
            int c = stream->readBytes(buff, ((size > sizeof(buff)) ? sizeof(buff) : size));

            // write to storage
            int written = Update.write(buff, c);
            if (written == c)
            {
                #ifdef AR_DEBUG
                Serial.println("Wrote " + String(c) + " bytes");
                #endif
                downloaded += written;
            }
            else
            {
                goto otaWifiFailed;
            }
        }
        else
        {
            // connection lost
            int retries = 20;
            while (retries > 0)
            {
                if (!stream->connected())
                {
                    WiFi.reconnect();
                    retries--;
                }
                else
                {
                    break;
                }
                ledstrip.setAll(Ledstrip::Rgbb(255, 0, 0, 31));
                delay(200);
            }
            if (retries == 0)
                goto otaWifiFailed;

            // reconnected
            ledstrip.setAll(Ledstrip::Rgbb(128, 128, 0, 31));
        }
        delay(10);
    } // while update not finished


    if(downloaded == totalSize)
    {
        if (Update.end(true))
        {
            delay(200);
            ESP.restart();
        }
        else
            goto otaWifiFailed;
    }
    else
        goto otaWifiFailed;

    // restart bt connection, in case OTA failed
otaWifiFailed:
    WiFi.disconnect(true);
    SerialBT.begin(btName);
    return false;
}

bool ARobot::otaBluetooth(char* md5, int totalSize)
{
    ledstrip.setAll(Ledstrip::Rgbb(128, 128, 0, 31));

    if (Update.begin(totalSize, U_FLASH))
    {
        Update.setMD5(md5);

        // request to send data
        print("+");

        // read all data from server
        long t = millis();
        int downloaded = 0;
        int written = 0;
        int packets = 0;
        int packetSize = 2048;
        uint8_t* buff = new uint8_t [packetSize];

        int i = 0;
        while (!Update.isFinished() && millis() - t < 5000)
        {
            // read data
            while (SerialBT.available() && i < packetSize)
            {
                buff[i] = SerialBT.read();
                i++;
            }

            // full packet or last packet
            if (i == packetSize || (downloaded > totalSize - packetSize && i > 0))
            {
                int w = Update.write(buff, i);
                if (w == i)
                {
                    written += w;

                    if (written % (packetSize * 50) == 0)
                        print("+");
                }
                else
                {
                    // flashing failed
                    return false;
                }

                packets++;
                t = millis();
                downloaded += i;
                i = 0;
            }
        }

        if (written == totalSize)
        {
            if(Update.end(true))
            {
                delay(200);
                ESP.restart();
            }
            else
            {
                return false;
            }
        }
    }
    return false;
}


// ----------------------------------------------------------------------------

void Gps::begin()
{
    Serial1.begin(9600, SERIAL_8N1, AR_RX1, AR_TX1);
};

bool Gps::read(int timeout)
{
    long t = millis();

    do
    {
        while (Serial1.available() > 0)
            if (encode(Serial1.read()))
                return true;
    } while (millis() - t < timeout);

    return false;
}

// ----------------------------------------------------------------------------
// Lorawan

// project-specific definitions
#define CFG_eu868 1
#define CFG_sx1276_radio 1

#include <lmic.h>
#include <hal/hal.h>

// Pin mapping
const lmic_pinmap lmic_pins = {
    .nss = AR_LORA_CS_PIN,
    .rxtx = LMIC_UNUSED_PIN,
    .rst = AR_LORA_RST_PIN,
    .dio = {AR_LORA_G0_PIN, AR_LORA_G1_PIN, LMIC_UNUSED_PIN},
};

// save the session info in RTC memory during deep sleep
RTC_DATA_ATTR u4_t lorawanNetid = 0;
RTC_DATA_ATTR devaddr_t lorawanDevaddr = 0;
RTC_DATA_ATTR u1_t lorawanNwkKey[16];
RTC_DATA_ATTR u1_t lorawanArtKey[16];
RTC_DATA_ATTR bool lorawanIsShutdown = false;
RTC_DATA_ATTR u4_t lorawanSequence_up = 0;
RTC_DATA_ATTR u4_t lorawanSequence_dn = 0;


// These callbacks are only used in over-the-air activation, so they are
// left empty here (we cannot leave them out completely unless
// DISABLE_JOIN is set in arduino-lmic/project_config/lmic_project_config.h,
// otherwise the linker will complain).





// callback of LMIC, which imposes its name
void onEvent (ev_t ev)
{
    switch(ev)
    {
        case EV_JOINING:
#ifdef AR_DEBUG
            Serial.println(F("EV_JOINING"));
#endif
            break;
        case EV_JOINED:
#ifdef AR_DEBUG
            Serial.println(F("EV_JOINED"));
#endif
            LMIC_getSessionKeys(&lorawanNetid, &lorawanDevaddr, lorawanNwkKey, lorawanArtKey);
            LMIC_setLinkCheckMode(0);
            ar.lorawan.joined = true;
            break;
        case EV_JOIN_FAILED:
#ifdef AR_DEBUG
            Serial.println(F("EV_JOIN_FAILED"));
#endif
            break;
        case EV_REJOIN_FAILED:
#ifdef AR_DEBUG
            Serial.println(F("EV_REJOIN_FAILED"));
#endif
            break;
        case EV_TXCOMPLETE:
#ifdef AR_DEBUG
            Serial.println(F("EV_TXCOMPLETE (includes waiting for RX windows)"));
            if (LMIC.txrxFlags & TXRX_ACK)
              Serial.println(F("Received ack"));
            if (LMIC.dataLen) {
              Serial.println(F("Received "));
              Serial.println(LMIC.dataLen);
              Serial.println(F(" bytes of payload"));
            }
#endif
            // advertise message sent and save state immediately
            ar.lorawan.txComplete = true;
            break;
        case EV_RXCOMPLETE:
            // data received in ping slot
#ifdef AR_DEBUG
            Serial.println(F("EV_RXCOMPLETE"));
#endif
            break;
        case EV_TXSTART:
#ifdef AR_DEBUG
            Serial.println(F("EV_TXSTART"));
#endif
            break;
        case EV_TXCANCELED:
#ifdef AR_DEBUG
            Serial.println(F("EV_TXCANCELED"));
#endif
            break;
        case EV_RXSTART:
            /* do not print anything -- it wrecks timing */
            break;
        case EV_JOIN_TXCOMPLETE:
#ifdef AR_DEBUG
            Serial.println(F("EV_JOIN_TXCOMPLETE: no JoinAccept"));
#endif
            break;
        default:
#ifdef AR_DEBUG
            Serial.print(F("Other event: "));
            Serial.println((unsigned) ev);
#endif
            break;
    }
}

void Lorawan::begin(bool restoreState)
{
    // LMIC init
    os_init();

    // Reset the MAC state. Session and pending data transfers will be discarded.
    LMIC_reset();

    // tolerate a clock error of the ESP32 in the timing of the RX1 and RX2 receive windows
    LMIC_setClockError(5 * MAX_CLOCK_ERROR / 100);

    if (lorawanIsShutdown && restoreState)
    {
        lorawanIsShutdown = false;
        LMIC_setSession(lorawanNetid, lorawanDevaddr, lorawanNwkKey, lorawanArtKey);
        LMIC_setSeqnoUp(lorawanSequence_up);
        LMIC.seqnoDn = lorawanSequence_dn;
    }
    else
    {
        lorawanDevaddr = 0;
        lorawanNetid = 0;
        lorawanSequence_up = 0;
        lorawanSequence_dn = 0;
        lorawanIsShutdown = false;
    }

    // never leave backup empty
    lmicBackup = LMIC;
}

void Lorawan::end()
{
    lorawanSequence_up = LMIC.seqnoUp;
    lorawanSequence_dn = LMIC.seqnoDn;
    LMIC_shutdown();
    lorawanIsShutdown = true;
}


void Lorawan::restoreState()
{
    ar.getDeepSleepData(&LMIC, sizeof(LMIC));

    // reset duty cycle (no limit is imposed)
    for (u1_t bi = 0; bi < MAX_BANDS; bi++)
    {
        LMIC.bands[bi].avail = 0;
    }
    LMIC.globalDutyAvail = 0;
}

void Lorawan::saveState()
{
    // write to rtc all the necessary data
    ar.setDeepSleepData(&lmicBackup, sizeof(lmicBackup));
}

// this function is polling/running a lorawan stack FSM until message has been sent
bool Lorawan::send(unsigned char* buffer, int size)
{
    txComplete = false;

    bool queued = false;

    // run lmic os during send operation, with some timeout
    unsigned long t = millis();
    while (txComplete == false && millis() - t < 10000)
    {
        if (!queued)
        {
            // Check if there is not a current TX/RX job running
            if (LMIC.opmode & OP_TXRXPEND)
            {
#ifdef AR_DEBUG
#endif
            }
            else
            {
                // Prepare upstream data transmission at the next possible time.
                int error = LMIC_setTxData2(1, buffer, size, 0);
#ifdef AR_DEBUG
                Serial.println("Packet queued (error code " + String(error) + ")");
                Serial.print("LMIC opmode = 0x");
                Serial.println(LMIC.opmode, HEX);
#endif
                queued = true;
            }
        }

        os_runloop_once();
    }

#ifdef AR_DEBUG
    if (Lorawan::txComplete)
        Serial.println("========= SENT ==========");
    else
        Serial.println("========= SEND FAILED ==========");
#endif
    return txComplete;
}

bool Lorawan::join()
{
    joined = false;

    bool queued = false;

    // run lmic os during join, with a timeout
    unsigned long t = millis();
    while (joined == false && millis() - t < 20000)
    {
        if (!queued)
        {
            // Check if there is not a current TX/RX job running
            if (LMIC.opmode & OP_TXRXPEND)
            {
#ifdef AR_DEBUG
#endif
            }
            else
            {
                // Prepare upstream data transmission at the next possible time.
                LMIC_startJoining();
#ifdef AR_DEBUG
                Serial.println("Join initiated");
#endif

                queued = true;
            }
        }
        os_runloop_once();
    }
#ifdef AR_DEBUG
    if (joined)
        Serial.println("========= JOINED ==========");
    else
        Serial.println("========= JOIN FAILED ==========");
#endif
    return joined;
}


// ----------------------------------------------------------------------------
// Internal humidity / temperature sensor

void HumidityTemperature::begin()
{
    SensirionI2CSht4x::begin(Wire);
}

void HumidityTemperature::sample()
{
    auto error = measureHighPrecision(temperature, humidity);

#ifdef AR_DEBUG
    char errorMessage[256];

    if (error)
        {
            ar.print("Error trying to execute SHT4x::measureHighPrecision(): ");
            errorToString(error, errorMessage, 256);
            Serial.println(errorMessage);
        }
#endif

}

float HumidityTemperature::readTemperature()
{
    return temperature;
}

float HumidityTemperature::readHumidity()
{
    return humidity;
}

// ----------------------------------------------------------------------------
// Turbidity sensor

float Turbidity::read()
{
    getAddr_ADS1100(ADC_TURBIDITY_ADDRESS);   // 0x48, 1001 000 (ADDR = GND)
    setGain(GAIN_ONE);          // RISK OF DAMAGE, DO NOT CHANGE!!!! 1x gain(default)
    setMode(MODE_SINGLE);    // Single-conversion mode
    setRate(RATE_128);       // 128SPS
    setOSMode(OSMODE_SINGLE);   // Set to start a single-conversion
    begin();

    int16_t raw = ADS1100::read();
    float result = raw / 2048.0 * 3.33;

    return result;
};

// ----------------------------------------------------------------------------
// Battery sensor

float Battery::read()
{
    getAddr_ADS1100(ADC_BATTERY_ADDRESS);   // 0x48, 1001 000 (ADDR = GND)
    setGain(GAIN_ONE);          // RISK OF DAMAGE, DO NOT CHANGE!!!! 1x gain(default)
    setMode(MODE_SINGLE);    // Single-conversion mode
    setRate(RATE_128);       // 128SPS
    setOSMode(OSMODE_SINGLE);   // Set to start a single-conversion
    begin();

    int16_t raw = ADS1100::read();
    float result = raw * 2.6 / 2048.0 * 3.33;

    return result;
};

// ----------------------------------------------------------------------------
// Ledstrip

void Ledstrip::begin()
{
    digitalWrite(AR_LEDSTRIP_DATA_PIN, LOW);
    pinMode(AR_LEDSTRIP_DATA_PIN, OUTPUT);
    digitalWrite(AR_LEDSTRIP_CLOCK_PIN, LOW);
    pinMode(AR_LEDSTRIP_CLOCK_PIN, OUTPUT);
};


void Ledstrip::writeByte(uint8_t b)
{
    uint8_t pos;
    for (pos = 0; pos <= 7; pos++)
    {
        digitalWrite(AR_LEDSTRIP_DATA_PIN, b >> (7-pos) & 1);
        digitalWrite(AR_LEDSTRIP_CLOCK_PIN, HIGH);
        digitalWrite(AR_LEDSTRIP_CLOCK_PIN, LOW);
    }
}

void Ledstrip::startFrame()
{
    writeByte(0);
    writeByte(0);
    writeByte(0);
    writeByte(0);
}

void Ledstrip::endFrame()
{
    writeByte(0);
    writeByte(0);
    writeByte(0);
    writeByte(0);
}

void Ledstrip::write(Rgbb color)
{
    writeByte(0b11100000 | color.brightness);
    writeByte(color.b);
    writeByte(color.g);
    writeByte(color.r);
}

void Ledstrip::writeColors(Rgbb* colors, int count)
{
    // first check that power consumption is within limits
    int totalPower = 0;
    for (int i = 0; i < count; i++)
    {
        int sum = colors[i].r + colors[i].g + colors[i].b;
        totalPower += sum * colors[i].brightness;
    }

    // user requests too much power, discard command
    if (totalPower > maxPower)
        return;

    startFrame();
    for(int i = 0; i < count; i++)
    {
        write(colors[i]);
    }
    endFrame();
}

Ledstrip::Rgbb Ledstrip::hsvToRgb(Hsvb hsv)
{
    Rgbb rgb;
    rgb.brightness = hsv.brightness;

    if (hsv.s == 0)
    {
        rgb.r = hsv.v;
        rgb.g = hsv.v;
        rgb.b = hsv.v;
        return rgb;
    }

    unsigned char region = hsv.h / 43;
    unsigned char remainder = (hsv.h - (region * 43)) * 6;

    unsigned char p = (hsv.v * (255 - hsv.s)) >> 8;
    unsigned char q = (hsv.v * (255 - ((hsv.s * remainder) >> 8))) >> 8;
    unsigned char t = (hsv.v * (255 - ((hsv.s * (255 - remainder)) >> 8))) >> 8;

    switch (region)
    {
        case 0:
            rgb.r = hsv.v; rgb.g = t; rgb.b = p;
            break;
        case 1:
            rgb.r = q; rgb.g = hsv.v; rgb.b = p;
            break;
        case 2:
            rgb.r = p; rgb.g = hsv.v; rgb.b = t;
            break;
        case 3:
            rgb.r = p; rgb.g = q; rgb.b = hsv.v;
            break;
        case 4:
            rgb.r = t; rgb.g = p; rgb.b = hsv.v;
            break;
        default:
            rgb.r = hsv.v; rgb.g = p; rgb.b = q;
            break;
    }

    return rgb;
}

void Ledstrip::writeColors(Hsvb* colors, int count)
{
    // first convert hsv to rgb
    Rgbb rgbColors[count];

    for (int i = 0; i < count; i++)
        rgbColors[i] = hsvToRgb(colors[i]);

    // then display
    writeColors(rgbColors, count);
}

// maxPower argument expressed here in milliamps !!!
void Ledstrip::setMaxPower(int maxPower)
{
    // convert from mA to internal units
    // one led consumes max 255 * 3 * 31 "units", equivalent to 60mA
    this->maxPower = (maxPower * 255 * 3 * 31) / 60;
}

void Ledstrip::off()
{
    Rgbb c;
    setAll(c);
}

void Ledstrip::setAll(Rgbb c)
{
    // check power consumption
    int oneled = (c.r + c.g + c.b) * c.brightness;
    int totalPower = oneled * AR_LEDSTRIP_NUM_LEDS;

    int step = 1;

    if (totalPower > maxPower)
    {
        if (totalPower / 2 <= maxPower)
            // reduce resolution to comply with max power
            step = 2;
        else
            // can't comply
            return;
    }

    // write all leds
    startFrame();
    for(int i = 0; i < AR_LEDSTRIP_NUM_LEDS; i += step)
    {
        write(c);
    }
    endFrame();
}

void Ledstrip::setAll(Hsvb hsv)
{
    Rgbb rgb = hsvToRgb(hsv);
    setAll(rgb);
}
