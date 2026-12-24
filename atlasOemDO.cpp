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

#include "atlasOemDO.h"

#include "Wire.h"


AtlasOemDO::AtlasOemDO()
{
    address = ATLASOEMDO_DEFAULT_ADDRESS;
    sampleDelay = ATLASOEMDO_READ_TIME;
}

void AtlasOemDO::clearCalibration()
{
    write_byte(ATLASOEMDO_CALIBRATION, ATLASOEMDO_CALIBRATION_CLEAR);
}

void AtlasOemDO::calibrateAtmospheric()
{
    write_byte(ATLASOEMDO_CALIBRATION, ATLASOEMDO_CALIBRATION_ATMOSPHERIC);
    delay(40);
}

void AtlasOemDO::calibrateZero()
{
    write_byte(ATLASOEMDO_CALIBRATION, ATLASOEMDO_CALIBRATION_ZERO);
    delay(40);
}

uint8_t AtlasOemDO::getCalibrationStatus()
{
    read_byte(ATLASOEMDO_CALIBRATION_CONFIRM);
    return i2c_data.value;
}

float AtlasOemDO::getSalinityCompensation()
{
    read_bytes(ATLASOEMDO_SALINITY_CONFIRMATION, 4);
    return i2c_data.value / 100.0;
}

void AtlasOemDO::setSalinityCompensation(float v)
{
    uint32_t fpv = uint32_t (v * 100.0);
    write_long(ATLASOEMDO_SALINITY_COMPENSATION, fpv);
}

float AtlasOemDO::getPressureCompensation()
{
    read_bytes(ATLASOEMDO_PRESSURE_CONFIRMATION, 4);
    return i2c_data.value / 100.0;
}

void AtlasOemDO::setPressureCompensation(float v)
{
    uint32_t fpv = uint32_t (v * 100.0);
    write_long(ATLASOEMDO_PRESSURE_COMPENSATION, fpv);
}

float AtlasOemDO::getTemperatureCompensation()
{
    read_bytes(ATLASOEMDO_TEMPERATURE_CONFIRMATION, 4);
    return i2c_data.value / 100.0;
}

void AtlasOemDO::setTemperatureCompensation(float v)
{
    uint32_t fpv = uint32_t (v * 100.0);
    write_long(ATLASOEMDO_TEMPERATURE_COMPENSATION, fpv);
}

float AtlasOemDO::read()
{
    read_bytes(ATLASOEMDO_DISSOLVED_OXYGEN, 4);
    return i2c_data.value / 100.0;
}

float AtlasOemDO::readSaturation()
{
    read_bytes(ATLASOEMDO_OXYGEN_SATURATION, 4);
    return i2c_data.value / 100.0;
}
