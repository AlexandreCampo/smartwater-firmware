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

#include "atlasOemEC.h"

#include "Wire.h"


AtlasOemEC::AtlasOemEC()
{
    address = ATLASOEMEC_DEFAULT_ADDRESS;
    sampleDelay = ATLASOEMEC_READ_TIME;
}

float AtlasOemEC::getType()
{
    read_bytes(ATLASOEMEC_TYPE, 2);
    return i2c_data.value / 100.0;
}

void AtlasOemEC::setType(float t)
{
    write_short(ATLASOEMEC_TYPE, t * 100);
}

bool AtlasOemEC::calibrating()
{
    read_byte(ATLASOEMEC_CALIBRATION_REQUEST);
    return i2c_data.value;
}

void AtlasOemEC::clearCalibration()
{
    write_byte(ATLASOEMEC_CALIBRATION_REQUEST, ATLASOEMEC_CALREQ_CLEAR);
}

void AtlasOemEC::calibrateDry()
{
    write_byte(ATLASOEMEC_CALIBRATION_REQUEST, ATLASOEMEC_CALREQ_DRY);
}

void AtlasOemEC::calibrateSingle(float v)
{
    write_long(ATLASOEMEC_CALIBRATION, v * 100);
    write_byte(ATLASOEMEC_CALIBRATION_REQUEST, ATLASOEMEC_CALREQ_SINGLE);
}

void AtlasOemEC::calibrateLow(float v)
{
    write_long(ATLASOEMEC_CALIBRATION, v * 100);
    write_byte(ATLASOEMEC_CALIBRATION_REQUEST, ATLASOEMEC_CALREQ_LOW);
}

void AtlasOemEC::calibrateHigh(float v)
{
    write_long(ATLASOEMEC_CALIBRATION, v * 100);
    write_byte(ATLASOEMEC_CALIBRATION_REQUEST, ATLASOEMEC_CALREQ_HIGH);
}

uint8_t AtlasOemEC::getCalibrationStatus()
{
    read_byte(ATLASOEMEC_CALIBRATION_CONFIRM);
    return i2c_data.value;
}

float AtlasOemEC::getTemperatureCompensation()
{
    read_bytes(ATLASOEMEC_TEMPERATURE_CONFIRMATION, 4);
    return i2c_data.value / 100.0;
}

void AtlasOemEC::setTemperatureCompensation(float v)
{
    uint32_t fpv = uint32_t (v * 100.0);
    write_long(ATLASOEMEC_TEMPERATURE_COMPENSATION, fpv);
}

float AtlasOemEC::read()
{
    read_bytes(ATLASOEMEC_CONDUCTIVITY, 4);
    return i2c_data.value / 100.0;
}

float AtlasOemEC::readTDS()
{
    read_bytes(ATLASOEMEC_TDS, 4);
    return i2c_data.value / 100.0;
}

float AtlasOemEC::readSalinity()
{
    read_bytes(ATLASOEMEC_SALINITY, 4);
    return i2c_data.value / 100.0;
}
