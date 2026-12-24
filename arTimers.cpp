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

#include "arTimers.h"

#include "aRobot.h"
#include "main.h"

#include <limits>
#include <ctime>
#include <cstring>

extern ARobot ar;

volatile bool ArTimers::interrupted = false;
volatile int debugvar = 0;

ArTimers::ArTimers()
{
}

void ArTimers::debug()
{
    Serial.println("Timers structure : ");

    for (int i = 0; i < TIMERS_NUM; i++)
    {
        Serial.println("Timer " + String(i));
        Serial.println("     - triggerTime = " + String(timersTable[i].triggerTime));
        Serial.println("     - period = " + String(timersTable[i].period));
        Serial.println("     - callback = " + String((unsigned long)timersTable[i].callback));
        Serial.println("     - running = " + String(timersTable[i].running));
        Serial.println("     - allocated = " + String(timersTable[i].allocated));
        Serial.println("     - periodic = " + String(timersTable[i].periodic));
        Serial.println("     - user = " + String((unsigned long)timersTable[i].user));
        Serial.println("     - doCallback = " + String(timersTable[i].doCallback));

    }
}

void ArTimers::begin(int timerId)
{
    this->espTimerId = timerId;

    memset(timersTable, 0, sizeof(ArTimer) * TIMERS_NUM);

    // init semaphore to advertise interrupt fired

    // init mutex

    // init a hw timer
    hwTimer = timerBegin(espTimerId, 80, true); //timer 0, div 80
    timerAttachInterrupt(hwTimer, &ArTimers::interruptHandler, true);  //attach callback
}

void ArTimers::end()
{
    timerStop(hwTimer);
}

int ArTimers::allocate()
{
    // go through list of timers, find one available
    for (int i = 0; i < TIMERS_NUM; i++)
    {
        if (timersTable[i].allocated == false)
        {
            timersTable[i].allocated = true;
            return i;
        }
    }

    return -1;
}

void ArTimers::free(int id)
{
    timersTable[id].allocated = false;
}

void ArTimers::setPeriod (int id, uint32_t period)
{
    timersTable[id].period = period;
    if (timersTable[id].running)
    {
        timersTable[id].triggerTime = getTime() + period;
        update(true);
    }
}

void ArTimers::addPeriod (int id, uint32_t period, bool start)
{
    timersTable[id].period = period;

    if (start)
    {
        timersTable[id].running = true;
        timersTable[id].doCallback = false;
    }

    if (timersTable[id].running)
    {
        timersTable[id].triggerTime += period;
        update(true);
    }
}

uint32_t ArTimers::getPeriod (int id)
{
    return timersTable[id].period;
}

bool ArTimers::isRunning(int id)
{
    return timersTable[id].running;
}

bool ArTimers::start(int id, bool periodic, uint32_t period, ArTimersCallback_t callback, void* user, bool triggerNow)
{
    if (!timersTable[id].allocated)
        return false;

    auto now = getTime();

    // set up timer
    timersTable[id].period = period;
    timersTable[id].callback = callback;
    timersTable[id].user = user;
    timersTable[id].periodic = periodic;

    if (triggerNow)
        timersTable[id].triggerTime = now;
    else
        timersTable[id].triggerTime = now + period;
    timersTable[id].running = true;
    timersTable[id].doCallback = false;

    update(true);

    return true;
}

bool ArTimers::start(int id)
{
    if (!timersTable[id].allocated)
        return false;

    auto now = getTime();
    timersTable[id].triggerTime = now + timersTable[id].period;
    timersTable[id].running = true;
    timersTable[id].doCallback = false;

    update(true);

    return true;
}

bool ArTimers::stop(int id)
{
    if (!timersTable[id].allocated)
        return false;

    timersTable[id].running = false;

    update(true);

    return true;
}

bool ArTimers::toggle (int id)
{
    if (!timersTable[id].allocated)
        return false;

    if (timersTable[id].running)
    {
        stop(id);
    }
    else
    {
        start(id);

    }
    return true;
}


uint32_t ArTimers::remaining(int id)
{
    if (!timersTable[id].allocated)
        return std::numeric_limits<uint32_t>::max();

    uint32_t time = getTime();

    if (time > timersTable[id].triggerTime)
        return 0;

    else
        return timersTable[id].triggerTime - time;
}

uint32_t ArTimers::getNextTriggerTime()
{
    return timerNextTriggerTime;
}

void ARDUINO_ISR_ATTR ArTimers::interruptHandler()
{
  interrupted = true;
  debugvar++;
}

// called by user when interruption has been detected, not time critical
void ArTimers::update(bool forced)
{
    uint32_t timerNextTriggerTime = 0;

    if (interrupted || forced)
    {
        timerStop(hwTimer);
        timerAlarmDisable(hwTimer);
        interrupted = false;
        auto now = getTime();

        do
        {
            for (int i = 0; i < TIMERS_NUM; i++)
            {
                if (timersTable[i].running)
                {
                    if (timersTable[i].triggerTime <= now)
                    {
                        // one-shot timer: stop
                        if (!timersTable[i].periodic)
                        {
                            timersTable[i].running = false;
                        }
                        // update trigger time
                        else
                        {
                            timersTable[i].triggerTime += timersTable[i].period;
                        }
                        // callback
                        if (timersTable[i].callback != NULL)
                        {
                            timersTable[i].doCallback = true;
                        }
                        else
                        {
                            timersTable[i].doCallback = false;
                        }
                    }
                }
            }
            for (int i = 0; i < TIMERS_NUM; i++)
            {
                if (timersTable[i].doCallback)
                {
                    timersTable[i].doCallback = false;
                    timersTable[i].callback(i, timersTable[i].user);
                }
            }

            timerNextTriggerTime = reschedule();
            now = ArTimers::getTime();
        } while (timerNextTriggerTime <= now);
    }
}


uint32_t ArTimers::reschedule()
{
    timerNextTriggerTime = std::numeric_limits<uint32_t>::max();

    // Find the timer with shortest timeout.
    for (int i = 0; i < TIMERS_NUM; i++)
    {
        if (timersTable[i].running == true)
        {
            if (timersTable[i].triggerTime < timerNextTriggerTime)
            {
                timerNextTriggerTime = timersTable[i].triggerTime;
            }
        }
    }

    if (timerNextTriggerTime != std::numeric_limits<uint32_t>::max())
    {
        timerStop(hwTimer);
        uint64_t delay = timerNextTriggerTime - getTime();
        timerAlarmWrite(hwTimer, delay * 1000 * 1000, false); //set time in us
        timerAlarmEnable(hwTimer);
        timerRestart(hwTimer);
        timerStart(hwTimer);
    }
    else
    {
        timerStop(hwTimer);
    }

    interrupted = false;

    return timerNextTriggerTime;
}

uint32_t ArTimers::getTime()
{
    time_t now;
    time(&now);

    return now;
}

void ArTimers::saveState()
{
    ar.setDeepSleepData((char*)timersTable, sizeof(ArTimer) * TIMERS_NUM);
}

void ArTimers::restoreState(int timerId)
{
    begin(timerId);
    ar.getDeepSleepData((char*)timersTable, sizeof(ArTimer) * TIMERS_NUM);
}
