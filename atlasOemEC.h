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

#ifndef ATLASOEMEC_H_
#define ATLASOEMEC_H_

// a basic driver for atlas scientific OEM sensor (dissolved oxygen)
#include "atlasOem.h"

// registers (beyond common ones)
#define ATLASOEMEC_TYPE                      0x08

#define ATLASOEMEC_CALIBRATION                   0x0A
#define ATLASOEMEC_CALIBRATION_REQUEST           0x0E
#define ATLASOEMEC_CALIBRATION_CONFIRM           0x0F

#define ATLASOEMEC_TEMPERATURE_COMPENSATION      0x10
#define ATLASOEMEC_TEMPERATURE_CONFIRMATION      0x14

#define ATLASOEMEC_CONDUCTIVITY                  0x18
#define ATLASOEMEC_TDS                           0x1C
#define ATLASOEMEC_SALINITY                      0x20

#define ATLASOEMEC_READ_TIME                     640
#define ATLASOEMEC_DEFAULT_ADDRESS               0x64

#define ATLASOEMEC_CALBIT_DRY                    1
#define ATLASOEMEC_CALBIT_SINGLE                 2
#define ATLASOEMEC_CALBIT_LOW                    4
#define ATLASOEMEC_CALBIT_HIGH                   8

#define ATLASOEMEC_CALREQ_CLEAR                  1
#define ATLASOEMEC_CALREQ_DRY                    2
#define ATLASOEMEC_CALREQ_SINGLE                 3
#define ATLASOEMEC_CALREQ_LOW                    4
#define ATLASOEMEC_CALREQ_HIGH                   5

class AtlasOemEC : public AtlasOem
{
public:

    AtlasOemEC();

    float getType();
    void setType(float t);
    bool calibrating();
    void clearCalibration();
    void calibrateDry();
    void calibrateSingle(float v);
    void calibrateLow(float v);
    void calibrateHigh(float v);
    uint8_t getCalibrationStatus();
    float getTemperatureCompensation();
    void setTemperatureCompensation(float v);
    float read();
    float readTDS();
    float readSalinity();
};

#endif // ATLASOEMEC_H_
