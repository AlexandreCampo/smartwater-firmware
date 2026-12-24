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

#ifndef ATLASOEMTEMP_H_
#define ATLASOEMTEMP_H_

// a basic driver for atlas scientific OEM sensor (generic class)
#include "atlasOem.h"

// registers (beyond common ones)

#define ATLASOEMTEMP_CALIBRATION                   0x08
#define ATLASOEMTEMP_CALIBRATION_REQUEST           0x0C
#define ATLASOEMTEMP_CALIBRATION_CONFIRM           0x0D

#define ATLASOEMTEMP_TEMPERATURE                   0x0E

#define ATLASOEMTEMP_READ_TIME                     420
#define ATLASOEMTEMP_DEFAULT_ADDRESS               0x68

#define ATLASOEMTEMP_CALREQ_CLEAR                  1
#define ATLASOEMTEMP_CALREQ_SINGLE                 2

class AtlasOemTemperature : public AtlasOem
{
public:

    AtlasOemTemperature();

    bool calibrating();
    void clearCalibration();
    void calibrate(float v);
    uint8_t getCalibrationStatus();
    float read();
};

#endif // ATLASOEMTEMP_H_
