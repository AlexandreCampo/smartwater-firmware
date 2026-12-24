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

#ifndef ATLASOEMDO_H_
#define ATLASOEMDO_H_

// a basic driver for atlas scientific OEM sensor (dissolved oxygen)
#include "atlasOem.h"

// registers (beyond the common ones)
#define ATLASOEMDO_CALIBRATION                   0x08
#define ATLASOEMDO_CALIBRATION_CONFIRM           0x09

#define ATLASOEMDO_SALINITY_COMPENSATION         0x0A
#define ATLASOEMDO_PRESSURE_COMPENSATION         0x0E
#define ATLASOEMDO_TEMPERATURE_COMPENSATION      0x12

#define ATLASOEMDO_SALINITY_CONFIRMATION         0x16
#define ATLASOEMDO_PRESSURE_CONFIRMATION         0x1A
#define ATLASOEMDO_TEMPERATURE_CONFIRMATION      0x1E

#define ATLASOEMDO_DISSOLVED_OXYGEN              0x22
#define ATLASOEMDO_OXYGEN_SATURATION             0x26

#define ATLASOEMDO_READ_TIME                     420
#define ATLASOEMDO_DEFAULT_ADDRESS               0x67

#define ATLASOEMDO_CALBIT_ATMOSPHERIC            1
#define ATLASOEMDO_CALBIT_ZERO                   2

#define ATLASOEMDO_CALIBRATION_CLEAR             1
#define ATLASOEMDO_CALIBRATION_ATMOSPHERIC       2
#define ATLASOEMDO_CALIBRATION_ZERO              3


class AtlasOemDO : public AtlasOem
{
public:
    AtlasOemDO();

    void clearCalibration();
    void calibrateAtmospheric();
    void calibrateZero();
    uint8_t getCalibrationStatus();

    float getSalinityCompensation();
    void setSalinityCompensation(float v);
    float getPressureCompensation();
    void setPressureCompensation(float v);
    float getTemperatureCompensation();
    void setTemperatureCompensation(float v);

    float read();
    float readSaturation();
};

#endif // ATLASOEMDO_H_
