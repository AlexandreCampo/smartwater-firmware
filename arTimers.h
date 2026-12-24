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

#ifndef ARTIMERS_H
#define ARTIMERS_H

#include <cstdint>


#include <Arduino.h>


typedef void (*ArTimersCallback_t)(int id, void *user);

#define TIMERS_NUM 16


class ArTimers
{
public:

    struct ArTimer
    {
        uint32_t triggerTime;
        uint32_t period;
        ArTimersCallback_t callback;
        bool running;
        bool allocated;
        bool periodic;
        void* user;
        bool doCallback;
    };


    ArTimers();

    void debug();

    void begin(int timerId);
    void end();

    int allocate();
    void free(int id);

    void setPeriod (int id, uint32_t period);
    void addPeriod (int id, uint32_t period, bool start = false);
    uint32_t getPeriod (int id);

    bool isRunning(int id);
    bool start(int id, bool periodic, uint32_t period, ArTimersCallback_t callback, void* user, bool triggerNow = false);
    bool start(int id);
    bool stop(int id);
    bool toggle(int id);
    uint32_t remaining(int id);
    uint32_t getNextTriggerTime();

    uint32_t reschedule();
    void update(bool forced = true);
    uint32_t getTime();
    static void interruptHandler();

    void saveState();
    void restoreState(int timerId);

    float debugRemain()
    {
        return timerReadSeconds(hwTimer);
    }

    ArTimer timersTable[TIMERS_NUM];
    int espTimerId;
    static volatile bool interrupted;
    hw_timer_t* hwTimer;
    uint32_t timerNextTriggerTime;
};


#endif
