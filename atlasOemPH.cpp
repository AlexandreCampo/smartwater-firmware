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

#include "atlasOemPH.h"

#include "Wire.h"


AtlasOemPH::AtlasOemPH()
{
    address = ATLASOEMPH_DEFAULT_ADDRESS;
    sampleDelay = ATLASOEMPH_READ_TIME;
}

void AtlasOemPH::calibrateLow(float v)
{
    write_long(ATLASOEMPH_CALIBRATION, v * 1000.0);
    write_byte(ATLASOEMPH_CALIBRATION_REQUEST, ATLASOEMPH_CALREQ_LOW);
}

void AtlasOemPH::calibrateMid(float v)
{
    write_long(ATLASOEMPH_CALIBRATION, v * 1000.0);
    write_byte(ATLASOEMPH_CALIBRATION_REQUEST, ATLASOEMPH_CALREQ_MID);
}

void AtlasOemPH::calibrateHigh(float v)
{
    write_long(ATLASOEMPH_CALIBRATION, v * 1000.0);
    write_byte(ATLASOEMPH_CALIBRATION_REQUEST, ATLASOEMPH_CALREQ_HIGH);
}

void AtlasOemPH::clearCalibration()
{
    write_byte(ATLASOEMPH_CALIBRATION_REQUEST, ATLASOEMPH_CALREQ_CLEAR);
}

bool AtlasOemPH::calibrating()
{
    read_byte(ATLASOEMPH_CALIBRATION_REQUEST);
    return i2c_data.value;
}

uint8_t AtlasOemPH::getCalibrationStatus()
{
    read_byte(ATLASOEMPH_CALIBRATION_CONFIRM);
    return i2c_data.value;
}

float AtlasOemPH::getTemperatureCompensation()
{
    read_bytes(ATLASOEMPH_TEMPERATURE_CONFIRMATION, 4);
    return i2c_data.value / 100.0;
}

void AtlasOemPH::setTemperatureCompensation(float v)
{
    uint32_t fpv = uint32_t (v * 100.0);
    write_long(ATLASOEMPH_TEMPERATURE_COMPENSATION, fpv);
}

float AtlasOemPH::read()
{
    read_bytes(ATLASOEMPH_PH, 4);
    return i2c_data.value / 1000.0;
}
