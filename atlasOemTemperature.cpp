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

#include "atlasOemTemperature.h"

#include "Wire.h"


AtlasOemTemperature::AtlasOemTemperature()
{
    address = ATLASOEMTEMP_DEFAULT_ADDRESS;
    sampleDelay = ATLASOEMTEMP_READ_TIME;
}

bool AtlasOemTemperature::calibrating()
{
    read_byte(ATLASOEMTEMP_CALIBRATION_REQUEST);
    return i2c_data.value;
}

void AtlasOemTemperature::clearCalibration()
{
    write_byte(ATLASOEMTEMP_CALIBRATION_REQUEST, ATLASOEMTEMP_CALREQ_CLEAR);
}

void AtlasOemTemperature::calibrate(float v)
{
    write_long(ATLASOEMTEMP_CALIBRATION, v * 1000);
    write_byte(ATLASOEMTEMP_CALIBRATION_REQUEST, ATLASOEMTEMP_CALREQ_SINGLE);
}

uint8_t AtlasOemTemperature::getCalibrationStatus()
{
    read_byte(ATLASOEMTEMP_CALIBRATION_CONFIRM);
    return i2c_data.value;
}

float AtlasOemTemperature::read()
{
    read_bytes(ATLASOEMTEMP_TEMPERATURE, 4);
    return i2c_data.value / 1000.0;
}

