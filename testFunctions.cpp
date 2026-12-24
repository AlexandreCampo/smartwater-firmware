/* ---------------------------------------------------------------------------- */
/*    Copyright (C) 2023 Alexandre Campo                                        */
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

#include "testFunctions.h"

#include "aRobot.h"
#include "main.h"

// use volatile keyword if the variable can be changed by different threads
volatile int testmode = TESTMODE_MAIN_MENU;
volatile bool testmodeChanged = false;
volatile int testSleepDelay = 10;
volatile bool continuousRead = false;
volatile bool continuousRawRead = false;

String testStr;

volatile char calRequest = 0;
volatile float calParam = 0;


void testFunctionsBluetoothHandler(char* buffer)
{
    // always allow returning to main menu
    char delims[] = {' ', '\n', '\r', 0};
    char* tok = strtok (buffer, delims);

    if (strcmp(tok, "menu") == 0)
        {
            feedWatchdog = true;
            testmode = TESTMODE_MAIN_MENU;
            testmodeChanged = true;
            continuousRead = false;
            continuousRawRead = false;
        }
    else
        {
            calRequest = 0;

            if (testmode == TESTMODE_MAIN_MENU)
                {
                    if (strcmp(tok, "setid") == 0)
                        {
                            // get the id
                            char* tok2 = strtok (NULL, delims);
                            int newId = atoi(tok2);

                            if (newId < 1 || newId > 50)
                                {
                                    ar.println("Provided ID is out of admitted range, no changes made.");
                                }
                            else
                                {
                                    ar.setId(newId);

                                    char tmp[64] = {0};
                                    sprintf(tmp, "Set robot ID to %03d", ar.getId());
                                    ar.println(tmp);
                                }
                        }
                    if (strcmp(tok, "id") == 0)
                        {
                            char tmp[64] = {0};
                            sprintf(tmp, "Robot ID is %03d", ar.getId());
                            ar.println(tmp);
                        }
                    if (strcmp(tok, "ls") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_LEDSTRIP;
                        }
                    if (strcmp(tok, "i") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_IMU;
                        }
                    if (strcmp(tok, "g") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_GPS;
                        }
                    if (strcmp(tok, "t") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_TURBIDITY;
                        }
                    if (strcmp(tok, "ht") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_INTERNAL_HUMIDITY_TEMPERATURE;
                        }
                    if (strcmp(tok, "ado") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_ADO;
                        }
                    if (strcmp(tok, "aph") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_APH;
                        }
                    if (strcmp(tok, "aec") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_AEC;
                        }
                    if (strcmp(tok, "atmp") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_ATEMPERATURE;
                        }
                    if (strcmp(tok, "scan") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_I2CSCAN;
                        }
                    if (strcmp(tok, "version") == 0)
                        {
                            ar.println("Version " SW_VERSION);
                        }
                    if (strcmp(tok, "sleep") == 0)
                        {
                            tok = strtok(NULL, delims);
                            testSleepDelay = atoi(tok);

                            testmode = TESTMODE_SLEEP;
                            testmodeChanged = true;
                        }
                    if (strcmp(tok, "time") == 0)
                        {
                            testmode = TESTMODE_TIME;
                            testmodeChanged = true;
                        }
                    if (strcmp(tok, "bat") == 0)
                        {
                            testmodeChanged = true;
                            testmode = TESTMODE_BATTERY;
                        }
                    if (strcmp(tok, "reset") == 0)
                        {
                            ar.reset();
                        }
                }
            else if (testmode == TESTMODE_ADO)
                {
                    if (strlen(tok) == 1)
                        {
                            testmodeChanged = true;
                            continuousRead = false;
                            continuousRawRead = false;
                            calRequest = tok[0];
                        }
                }
            else if (testmode == TESTMODE_ATEMPERATURE)
                {
                    if (strlen(tok) == 1)
                        {
                            testmodeChanged = true;
                            continuousRead = false;
                            continuousRawRead = false;
                            calRequest = tok[0];
                            if (calRequest == 't')
                                {
                                    tok = strtok(NULL, delims);
                                    calParam = atof(tok);
                                }
                        }
                }
            else if (testmode == TESTMODE_AEC)
                {
                    if (strlen(tok) == 1)
                        {
                            testmodeChanged = true;
                            continuousRead = false;
                            continuousRawRead = false;
                            calRequest = tok[0];
                            if (calRequest == 'K' || calRequest == 'k' || calRequest == 'p' || calRequest == 'l' || calRequest == 'h')
                                {
                                    tok = strtok(NULL, delims);
                                    calParam = atof(tok);
                                }
                        }
                }
            else if (testmode == TESTMODE_APH)
                {
                    if (strlen(tok) == 1)
                        {
                            testmodeChanged = true;
                            continuousRead = false;
                            continuousRawRead = false;
                            calRequest = tok[0];
                            if (calRequest == 'l' || calRequest == 'm' || calRequest == 'h')
                                {
                                    tok = strtok(NULL, delims);
                                    calParam = atof(tok);
                                }
                        }
                }
        }
}

void gpsSendUBX(uint8_t clas, uint8_t id, int length, uint8_t* payload, uint8_t* buffer)
{
    int p = 0;
    buffer[p++] = 0xB5;
    buffer[p++] = 0x62;
    buffer[p++] = clas;
    buffer[p++] = id;
    buffer[p++] = length & 0xFF;
    buffer[p++] = (length >> 8) & 0xFF;

    for (int i =0; i < length; i++)
        buffer[p++] = payload[i];

    // checksum
    unsigned char cka = 0, ckb = 0;
    int max = p;
    for (int i = 2; i < max; i++)
        {
            cka += buffer[i];
            ckb += cka;
        }

    buffer[p++] = cka;
    buffer[p++] = ckb;
    buffer[p] = 0;

    while (p > Serial1.availableForWrite()) { }
    Serial1.write((const unsigned char*)buffer, p);
}

void readGPS(int duration)
{
    char buffer[256];
    int pos = 0;

    uint32_t t = millis();
    while (1)
        {
            if (millis() - t > duration)
                break;

            pos = 0;
            while (Serial1.available())
                {
                    uint8_t c = Serial1.read();

                    if (c == '$')
                        {
                            while (c != 10)
                                {
                                    c = Serial1.read();
                                }
                        }
                    else
                        {
                            buffer[pos++] = c;
                        }

                    delay(10);
                }

            if (pos > 0)
                {
                    String str;
                    for (int i = 0; i < pos; i++)
                        str += String((int) buffer[i], HEX) + " ";
                    str += "+++";
                    ar.println(str);
                }
        }
}

void testFunctionsLoop()
{
    // reset watchdog timer (feed watchdog)
    if (feedWatchdog)
        timerWrite(watchdogTimer, 0);

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // just wait
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    delay(100);

#ifdef AR_DEBUG
    static uint32_t counter = 0;
    Serial.print(".");
    counter++;
    if (counter % 50 == 0)
        Serial.println("_");
#endif

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // disable all devices if entered in main menu
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_MAIN_MENU)
        {
            if (testmodeChanged)
                {
                    ar.disableAllDevices();

                    ar.println("\nMenu options : ");
                    ar.println("- switch to monitoring mode = start");
                    ar.println("- get robot ID = id");
                    ar.println("- ledstrip = ls");
                    ar.println("- internal humidity/temperature = ht");
                    ar.println("- imu = i");
                    ar.println("- gps = g");
                    ar.println("- turbidity = t");
                    ar.println("- deep sleep x seconds = sleep x");
                    ar.println("- rtc get time = time");
                    ar.println("- battery level = bat");
                    ar.println("- i2c scan = scan");
                    ar.println("- version = version");
                    ar.println("- reset = reset");
                    ar.println("- atlas DO = ado");
                    ar.println("- atlas pH = aph");
                    ar.println("- atlas EC = aec");
                    ar.println("- atlas temperature = atmp");

                    testmodeChanged = false;
                }
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // led strip
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_LEDSTRIP)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_VPOWER);
                    ar.ledstrip.begin();
                    testmodeChanged = false;
                }

            ar.println("> Set to green");
            ar.ledstrip.setAll(Ledstrip::Rgbb(0, 255, 0, 10));
            delay(1000);
            ar.println("> Set to blue");
            ar.ledstrip.setAll(Ledstrip::Rgbb(0, 0, 255, 10));
            delay(1000);
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // GPS
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_GPS)
        {
            if (testmodeChanged)
                {
                    ar.println("> gps init 1");
                    ar.enable(AR_GPS);
                    ar.gps.begin();
                    ar.println("> gps init 2");
                    testmodeChanged = false;

                    // Configure accurate timepulse (for TDOA for instance)
                    uint8_t ubxBuffer[256];
                    readGPS(5000);

                    uint8_t disableSBAS[] = {0x00, 0x00, 0x00, 0x00,
                                             0x00, 0x00, 0x00, 0x00
                    };
                    ar.println("> disable SBAS");

                    gpsSendUBX(0x06, 0x16, 8, disableSBAS, ubxBuffer);
                    readGPS(2000);

                    // now issue config command for timepulse

                    // http://courses.cs.tau.ac.il/embedded/projects/fall2011/gps_tracker/files/u-blox5_Protocol_Specifications(GPS.G5-X-07036).pdf
                    // 2 chars start
                    // class + id
                    // length
                    // pulse interval
                    // pulse duration
                    // status
                    // timerRef
                    // always on
                    // reserved
                    // antenna delay
                    // group delay
                    // user delay
                    // crc 2 bytes
                    uint8_t setTimepulse[] = {0x20, 0xA1, 0x07, 0x00,
                                              0x50, 0xC3, 0x00, 0x00,
                                              0x01,
                                              0x01,
                                              0x01,
                                              0x00,
                                              0x32, 0x00,
                                              0x00, 0x00,
                                              0x00, 0x00, 0x00, 0x00
                    };

                    ar.println("> setting time pulse");

                    gpsSendUBX(0x06, 0x07, 20, setTimepulse, ubxBuffer);
                    readGPS(2000);
                }

            // LOOP
            ar.gps.read();

            ar.print("Location: ");
            if (ar.gps.location.isValid())
                {
                    ar.print(ar.gps.location.lat(), 6);
                    ar.print(",");
                    ar.print(ar.gps.location.lng(), 6);
                }
            else
                {
                    ar.print("INVALID");
                }

            ar.print("  Date/Time: ");
            if (ar.gps.date.isValid())
                {
                    ar.print(ar.gps.date.month());
                    ar.print("/");
                    ar.print(ar.gps.date.day());
                    ar.print("/");
                    ar.print(ar.gps.date.year());
                }
            else
                {
                    ar.print("INVALID");
                }

            ar.print(" ");
            if (ar.gps.time.isValid())
                {
                    if (ar.gps.time.hour() < 10) ar.print("0");
                    ar.print(ar.gps.time.hour());
                    ar.print(":");
                    if (ar.gps.time.minute() < 10) ar.print("0");
                    ar.print(ar.gps.time.minute());
                    ar.print(":");
                    if (ar.gps.time.second() < 10) ar.print("0");
                    ar.print(ar.gps.time.second());
                    ar.print(".");
                    if (ar.gps.time.centisecond() < 10) ar.print("0");
                    ar.print(ar.gps.time.centisecond());
                }
            else
                {
                    ar.print("INVALID");
                }

            ar.println();
            delay(1000);
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Turbidity
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_TURBIDITY)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_SENSORBOARD);
                    ar.enable(AR_TURBIDITY);
                    ar.turbidity.begin();
                    testmodeChanged = false;
                }

            float t = ar.turbidity.read();

            ar.print("Turbidity: ");
            ar.println(t);

            delay(1000);
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Internal humidity & temperature
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_INTERNAL_HUMIDITY_TEMPERATURE)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_HT);
                    ar.ht.begin();
                    testmodeChanged = false;
                }

            ar.ht.sample();
            float h = ar.ht.readHumidity();
            float t = ar.ht.readTemperature();

            ar.print("Internal t: " + String(t) + " deg (c)");
            ar.println(", humidity: " + String(h) + " %");

            delay(1000);
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // I2C SCAN
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_I2CSCAN)
        {
            if (testmodeChanged)
                {
                    // local devices
                    ar.enable(AR_BATSENSE);
                    ar.enable(AR_VPOWER);
                    ar.enable(AR_HT);

                    // sensorboard devices
                    ar.enable(AR_SENSORBOARD);
                    ar.enable(AR_OXYGEN);
                    ar.enable(AR_TEMPERATURE);
                    ar.enable(AR_CONDUCTIVITY);
                    ar.enable(AR_PH);
                    ar.enable(AR_TURBIDITY);

                    testmodeChanged = false;
                }

            byte error, address;
            int nDevices;

            ar.println("> Scanning i2c...");

            nDevices = 0;
            for(address = 1; address < 127; address++ )
                {
                    // The i2c_scanner uses the return value of
                    // the Write.endTransmisstion to see if
                    // a device did acknowledge to the address.
                    Wire.beginTransmission(address);
                    error = Wire.endTransmission();

                    if (error == 0)
                        {
                            ar.print("> I2C device found at address 0x");
                            if (address<16)
                                ar.print("0");
                            ar.print(address,HEX);
                            ar.println("   !");

                            nDevices++;
                        }
                    else if (error==4)
                        {
                            ar.print("Unknown error at address 0x");
                            if (address<16)
                                ar.print("0");
                            ar.println(address,HEX);
                        }
                }
            if (nDevices == 0)
                ar.println("> No I2C devices found\n");
            else
                ar.println("> done\n");

            delay(4000);           // wait 4 seconds for next scan
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // SLEEP
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_SLEEP)
        {
            if (testmodeChanged)
                {
                    testmodeChanged = false;
                }

            time_t tnow;
            char strftime_buf[64];
            struct tm timeinfo;
            localtime_r(&tnow, &timeinfo);
            strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
            printf("> Uptime since boot: %s\n", asctime(&timeinfo));

            ar.println("> Delay = " + String(testSleepDelay));

            ar.println("> Go to sleep now !");
            delay (1000);

            // turn off all power, will reboot after delay
            ar.deepSleep(testSleepDelay);
        }

    if (testmode == TESTMODE_TIME)
        {
            if (testmodeChanged)
                {
                    testmodeChanged = false;
                }

            time_t tnow;
            char strftime_buf[64];
            struct tm timeinfo;
            localtime_r(&tnow, &timeinfo);
            strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
            printf("Uptime since boot: %s\n", asctime(&timeinfo));

            delay(500);
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Battery
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_BATTERY)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_BATSENSE);
                    testmodeChanged = false;
                }

            float v = ar.battery.read();
            ar.println("> Battery = " + String(v) + "V");

            delay(1000);
        }


    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Atlas DO
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_ADO)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_SENSORBOARD);
                    ar.enable(AR_TEMPERATURE);
                    ar.enable(AR_OXYGEN);
                    delay(999);
                    ar.oxygen.activate();
                    delay(100);
                    ar.temperature.activate();
                    delay(100);
                    testmodeChanged = false;

                    if (calRequest == 'r')
                        {
                            float temperature = ar.temperature.sampleAndRead();
                            ar.oxygen.setTemperatureCompensation(temperature);
                            float res = ar.oxygen.sampleAndRead();

                            ar.println("> Oxygen: " + String(res) + "mg/L, at " + String(temperature, 2) + "C");
                        }
                    if (calRequest == 'R')
                        {
                            ar.println("Continuous readings turned on");
                            continuousRead = true;
                        }
                    if (calRequest == 'w')
                        {
                            ar.oxygen.setTemperatureCompensation(25.0);
                            float res = ar.oxygen.sampleAndRead();

                            ar.println("> raw Oxygen: " + String(res) + "mg/L");
                        }
                    if (calRequest == 'W')
                        {
                            ar.println("Continuous raw readings turned on");
                            continuousRawRead = true;
                        }
                    if (calRequest == 'a')
                        {
                            ar.oxygen.calibrateAtmospheric();
                            ar.println("> Calibrated to atomospheric levels");
                        }
                    if (calRequest == 'z')
                        {
                            ar.oxygen.calibrateZero();
                            ar.println("> Calibrated to zero dissolved oxygen");
                        }
                    if (calRequest == 's')
                        {
                            char c = ar.oxygen.getCalibrationStatus();

                            if (c == 0)
                                ar.println("> No calibration found");
                            if (c & ATLASOEMDO_CALBIT_ZERO)
                                ar.println("> Zero DO calibrated");
                            if (c & ATLASOEMDO_CALBIT_ATMOSPHERIC)
                                ar.println("> Atmosphere calibrated");
                        }
                    if (calRequest == 'c')
                        {
                            ar.oxygen.clearCalibration();
                            ar.println("> Calibration cleared");
                        }
                    if (calRequest == '0')
                        {
                            ar.oxygen.setLed(false);
                            ar.println("> LED turned off");
                        }
                    if (calRequest == '1')
                        {
                            ar.oxygen.setLed(true);
                            ar.println("> LED turned on");
                        }

                    ar.println();
                    ar.println("Atlas dissolved oxygen sensor options : ");
                    ar.println("- read = r");
                    ar.println("- read continuous = R");
                    ar.println("- raw read = w");
                    ar.println("- raw read continuous = W");
                    ar.println("- calibrate to atmosphere = a");
                    ar.println("- calibrate to zero oxygen = z");
                    ar.println("- clear calibration = c");
                    ar.println("- status of calibration = s");
                    ar.println("- turn LED off = 0");
                    ar.println("- turn LED on = 1");
                    ar.println("- return to main menu = menu\n");
                }

            if (continuousRead == true)
                {
                    float temperature = ar.temperature.sampleAndRead();
                    ar.oxygen.setTemperatureCompensation(temperature);
                    float res = ar.oxygen.sampleAndRead();

                    ar.println("> Oxygen: " + String(res) + "mg/L, at " + String(temperature, 2) + "C");
                }
            else if (continuousRawRead == true)
                {
                    ar.oxygen.setTemperatureCompensation(25.0);
                    float res = ar.oxygen.sampleAndRead();

                    ar.println("> raw Oxygen: " + String(res) + "mg/L");
                }
            else
                {
                    delay(250);
                }
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Atlas Temperature
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_ATEMPERATURE)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_SENSORBOARD);
                    ar.enable(AR_TEMPERATURE);
                    delay(999);
                    ar.temperature.activate();
                    testmodeChanged = false;

                    if (calRequest == 'r')
                        {
                            float res = ar.temperature.sampleAndRead();

                            ar.println("> Temperature: " + String(res) + " degrees (c)");
                        }
                    if (calRequest == 'R')
                        {
                            ar.println("Continuous readings turned on");
                            continuousRead = true;
                        }
                    if (calRequest == 't')
                        {
                            ar.temperature.calibrate(calParam);
                            ar.println("> Calibrated to " + String(calParam) + " degrees (c)");
                        }
                    if (calRequest == 's')
                        {
                            char c = ar.temperature.getCalibrationStatus();

                            if (c == '0')
                                ar.println("> No calibration found");
                            else
                                ar.println("> Calibrated");
                        }
                    if (calRequest == 'c')
                        {
                            ar.temperature.clearCalibration();
                            ar.println("> Calibration cleared");
                        }
                    if (calRequest == '0')
                        {
                            ar.temperature.setLed(false);
                            ar.println("> LED turned off");
                        }
                    if (calRequest == '1')
                        {
                            ar.temperature.setLed(true);
                            ar.println("> LED turned on");
                        }

                    ar.println();
                    ar.println("Atlas temperature sensor options : ");
                    ar.println("- read = r");
                    ar.println("- read continuous = R");
                    ar.println("- calibrate to temperature x = t x");
                    ar.println("- clear calibration = c");
                    ar.println("- status of calibration = s");
                    ar.println("- turn LED off = 0");
                    ar.println("- turn LED on = 1");
                    ar.println("- return to main menu = menu\n");
                }

            if (continuousRead == true)
                {
                    float res = ar.temperature.sampleAndRead();

                    ar.println("> Temperature: " + String(res) + " degrees (C)");
                }
            else
                {
                    delay(250);
                }
        }

    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Atlas Conductivity
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_AEC)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_SENSORBOARD);
                    ar.enable(AR_CONDUCTIVITY);
                    ar.enable(AR_TEMPERATURE);
                    delay(999);
                    ar.conductivity.activate();
                    delay(100);
                    ar.temperature.activate();
                    delay(100);
                    testmodeChanged = false;

                    if (calRequest == 'r')
                        {
                            float temperature = ar.temperature.sampleAndRead();
                            ar.conductivity.setTemperatureCompensation(temperature);
                            float res = ar.conductivity.sampleAndRead();
                            ar.println("> Conductivity: " + String(res) + " usiemens, at " + String(temperature, 2) + "C");
                        }
                    if (calRequest == 'R')
                        {
                            ar.println("Continuous readings turned on");
                            continuousRead = true;
                        }
                    if (calRequest == 'w')
                        {
                            ar.conductivity.setTemperatureCompensation(25.0);
                            float res = ar.conductivity.sampleAndRead();
                            ar.println("> raw Conductivity: " + String(res) + " usiemens");
                        }
                    if (calRequest == 'W')
                        {
                            ar.println("Continuous raw readings turned on");
                            continuousRawRead = true;
                        }
                    if (calRequest == 'd')
                        {
                            ar.conductivity.calibrateDry();
                            ar.println("> Calibrated dry");
                        }
                    if (calRequest == 't')
                        {
                            float type = ar.conductivity.getType();
                            ar.println("> Set to type " + String(type, 2));
                        }
                    if (calRequest == 'h')
                        {
                            ar.conductivity.calibrateHigh(calParam);
                            ar.println("> Calibrated high to " + String(calParam) + " usiemens");
                        }
                    if (calRequest == 'l')
                        {
                            ar.conductivity.calibrateLow(calParam);
                            ar.println("> Calibrated low to " + String(calParam) + " usiemens ");
                        }
                    if (calRequest == 'p')
                        {
                            ar.conductivity.calibrateSingle(calParam);
                            ar.println("> Calibrated single point to " + String(calParam) + " usiemens");
                        }
                    if (calRequest == 's')
                        {
                            char c = ar.conductivity.getCalibrationStatus();

                            if (c == 0)
                                ar.println("> No calibration found");
                            if (c & ATLASOEMEC_CALBIT_DRY)
                                ar.println("> Calibrated dry");
                            if (c & ATLASOEMEC_CALBIT_SINGLE)
                                ar.println("> Calibrated single point");
                            if (c & ATLASOEMEC_CALBIT_LOW)
                                ar.println("> Calibrated low point");
                            if (c & ATLASOEMEC_CALBIT_HIGH)
                                ar.println("> Calibrated high point");
                        }
                    if (calRequest == 'c')
                        {
                            ar.conductivity.clearCalibration();
                            ar.println("> Calibration cleared");
                        }
                    if (calRequest == 'K' || calRequest == 'k')
                        {
                            ar.conductivity.setType(calParam);
                            ar.println("> Set probe type to K=" + String(calParam));
                        }
                    if (calRequest == '0')
                        {
                            ar.conductivity.setLed(false);
                            ar.println("> LED turned off");
                        }
                    if (calRequest == '1')
                        {
                            ar.conductivity.setLed(true);
                            ar.println("> LED turned on");
                        }

                    ar.println();
                    ar.println("Atlas conductivity sensor options : ");
                    ar.println("- read = r");
                    ar.println("- read continuous = R");
                    ar.println("- raw read = w");
                    ar.println("- raw read continuous = W");
                    ar.println("- set probe type K 0.1 or 1 or 10 = K x");
                    ar.println("- get probe type = t");
                    ar.println("- calibrate dry = d");
                    ar.println("- calibrate single point to value x = p x");
                    ar.println("- calibrate low to value x = l x");
                    ar.println("- calibrate high to value x = h x");
                    ar.println("- clear calibration = c");
                    ar.println("- status of calibration = s");
                    ar.println("- turn LED off = 0");
                    ar.println("- turn LED on = 1");
                    ar.println("- return to main menu = menu\n");
                }

            if (continuousRead == true)
                {
                    float temperature = ar.temperature.sampleAndRead();
                    ar.conductivity.setTemperatureCompensation(temperature);
                    delay(10);
                    float res = ar.conductivity.sampleAndRead();
                    ar.println("> Conductivity: " + String(res) + " usiemens, at " + String(temperature, 2) + "C");
                }
            else if (continuousRawRead == true)
                {
                    ar.conductivity.setTemperatureCompensation(25.0);
                    float res = ar.conductivity.sampleAndRead();
                    ar.println("> raw Conductivity: " + String(res) + " usiemens");
                }
            else
                {
                    delay(250);
                }
        }
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    // Atlas pH
    // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if (testmode == TESTMODE_APH)
        {
            if (testmodeChanged)
                {
                    ar.enable(AR_SENSORBOARD);
                    ar.enable(AR_TEMPERATURE);
                    ar.enable(AR_PH);
                    delay(999);
                    ar.temperature.activate();
                    delay(100);
                    ar.pH.activate();
                    delay(100);
                    testmodeChanged = false;

                    if (calRequest == 'r')
                        {
                            float temperature = ar.temperature.sampleAndRead();
                            ar.pH.setTemperatureCompensation(temperature);
                            float res = ar.pH.sampleAndRead();

                            ar.println("> pH: " + String(res) + ", at " + String(temperature, 2) + "C");
                        }
                    if (calRequest == 'R')
                        {
                            ar.println("Continuous readings turned on");
                            continuousRead = true;
                        }
                    if (calRequest == 'w')
                        {
                            ar.pH.setTemperatureCompensation(25.0);
                            float res = ar.pH.sampleAndRead();

                            ar.println("> raw pH: " + String(res));
                        }
                    if (calRequest == 'W')
                        {
                            ar.println("Continuous raw readings turned on");
                            continuousRawRead = true;
                        }
                    if (calRequest == 'm')
                        {
                            float temperature = ar.temperature.sampleAndRead();
                            ar.pH.calibrateMid(calParam);
                            ar.println("> Calibrated mid to " + String(calParam));
                        }
                    if (calRequest == 'h')
                        {
                            float temperature = ar.temperature.sampleAndRead();
                            ar.pH.calibrateHigh(calParam);
                            ar.println("> Calibrated high to " + String(calParam));
                        }
                    if (calRequest == 'l')
                        {
                            float temperature = ar.temperature.sampleAndRead();
                            ar.pH.calibrateLow(calParam);
                            ar.println("> Calibrated low to " + String(calParam));
                        }
                    if (calRequest == 's')
                        {
                            unsigned char c = ar.pH.getCalibrationStatus();

                            if (c == 0)
                                ar.println("> No calibration found");
                            if (c & ATLASOEMPH_CALBIT_LOW)
                                ar.println("> Calibrated low point");
                            if (c & ATLASOEMPH_CALBIT_MID)
                                ar.println("> Calibrated mid point");
                            if (c & ATLASOEMPH_CALBIT_HIGH)
                                ar.println("> Calibrated high point");
                        }
                    if (calRequest == 'c')
                        {
                            ar.pH.clearCalibration();
                            ar.println("> Calibration cleared");
                        }
                    if (calRequest == '0')
                        {
                            ar.pH.setLed(false);
                            ar.println("> LED turned off");
                        }
                    if (calRequest == '1')
                        {
                            ar.pH.setLed(true);
                            ar.println("> LED turned on");
                        }

                    ar.println();
                    ar.println("Atlas pH sensor options : ");
                    ar.println("- read = r");
                    ar.println("- read continuous = R");
                    ar.println("- raw read = w");
                    ar.println("- raw read continuous = W");
                    ar.println("- calibrate low to value x = l x");
                    ar.println("- calibrate low to value x = m x");
                    ar.println("- calibrate high to value x = h x");
                    ar.println("- clear calibration = c");
                    ar.println("- status of calibration = s");
                    ar.println("- turn LED off = 0");
                    ar.println("- turn LED on = 1");
                    ar.println("- return to main menu = menu\n");
                }

            if (continuousRead == true)
                {
                    float temperature = ar.temperature.sampleAndRead();
                    ar.pH.setTemperatureCompensation(temperature);
                    float res = ar.pH.sampleAndRead();

                    ar.println("> pH: " + String(res) + ", at " + String(temperature, 2) + "C");
                }
            else if (continuousRawRead == true)
                {
                    ar.pH.setTemperatureCompensation(25.0);
                    float res = ar.pH.sampleAndRead();

                    ar.println("> pH: " + String(res));
                }
            else
                {
                    delay(250);
                }
        }
}
