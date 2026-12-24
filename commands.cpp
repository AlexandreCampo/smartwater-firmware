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

#include "main.h"
#include "utils.h"

void processCommands(char* btBuffer)
{
    // Analyze command
    String str(btBuffer);

    ar.print("Got command : ");
    ar.println(str);

    if (str.startsWith("sf"))
    {
        monitoringSendStatus();
    }
    if (str.startsWith("tx"))
    {
        ar.println("toggle tx");
        timers.toggle(params.timerTransmitId);
        monitoringSendStatus();
    }
    if (str.startsWith("sleep"))
    {
        ar.println("toggle sleep ");
        if (params.sleepEnabled)
            params.sleepEnabled = false;
        else
            params.sleepEnabled = true;
        monitoringSendStatus();
        delay(1000);
    }
    if (str.startsWith("ptx"))
    {
        int p = getInt(str);
        ar.print("Set tx period ");
        timers.setPeriod(params.timerTransmitId, p);
        ar.print(String(p) + "\n");
    }
    if (str.startsWith("bat"))
    {
        float v = ar.battery.read();
        ar.print("Battery = " + String(v) + "V\n");
    }
}
