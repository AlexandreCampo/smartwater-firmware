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

#ifndef ATLASOEMPH_H_
#define ATLASOEMPH_H_

// a basic driver for atlas scientific OEM sensor (dissolved oxygen)
#include "atlasOem.h"

// registers (beyond common ones)
#define ATLASOEMPH_CALIBRATION                   0x08
#define ATLASOEMPH_CALIBRATION_REQUEST           0x0C
#define ATLASOEMPH_CALIBRATION_CONFIRM           0x0D

#define ATLASOEMPH_TEMPERATURE_COMPENSATION      0x0E
#define ATLASOEMPH_TEMPERATURE_CONFIRMATION      0x12

#define ATLASOEMPH_PH                            0x16

#define ATLASOEMPH_READ_TIME                     420
#define ATLASOEMPH_DEFAULT_ADDRESS               0x65

#define ATLASOEMPH_CALBIT_LOW                    1
#define ATLASOEMPH_CALBIT_MID                    2
#define ATLASOEMPH_CALBIT_HIGH                   4

#define ATLASOEMPH_CALREQ_CLEAR                  1
#define ATLASOEMPH_CALREQ_LOW                    2
#define ATLASOEMPH_CALREQ_MID                    3
#define ATLASOEMPH_CALREQ_HIGH                   4

class AtlasOemPH : public AtlasOem
{
public:

    AtlasOemPH();

    bool calibrating();
    void clearCalibration();
    void calibrateLow(float v);
    void calibrateMid(float v);
    void calibrateHigh(float v);
    uint8_t getCalibrationStatus();
    float getTemperatureCompensation();
    void setTemperatureCompensation(float v);
    float read();
};

#endif // ATLASOEMPH_H_
