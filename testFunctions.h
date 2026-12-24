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

#ifndef TEST_FUNCTIONS_H
#define TEST_FUNCTIONS_H

typedef enum
    {
        TESTMODE_MAIN_MENU,
        TESTMODE_LEDSTRIP,
        TESTMODE_IMU,
        TESTMODE_GPS,
        TESTMODE_I2CSCAN,
        TESTMODE_LORA,
        TESTMODE_TURBIDITY,
        TESTMODE_INTERNAL_HUMIDITY_TEMPERATURE,
        TESTMODE_SLEEP,
        TESTMODE_BATTERY,
        TESTMODE_TIME,
        TESTMODE_GETPOS,
        TESTMODE_ADO,
        TESTMODE_APH,
        TESTMODE_AEC,
        TESTMODE_ATEMPERATURE,
        TESTMODE_LORAWAN,
        TESTMODE_CAL_ATEMPERATURE,
        TESTMODE_CAL_AEC,
        TESTMODE_CAL_APH,
        TESTMODE_CAL_ADO
    } TestMode;


extern volatile int testmode;
extern volatile bool testmodeChanged;

void testFunctionsBluetoothHandler(char* tok);
void testFunctionsLoop();


#endif
