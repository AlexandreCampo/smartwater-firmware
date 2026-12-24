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

#include "atlasOem.h"

#include "Wire.h"


AtlasOem::AtlasOem()
{
}

void AtlasOem::begin(char address)
{
    this->address = address;
}

void AtlasOem::begin()
{
}

bool AtlasOem::write_byte(char reg, char c)
{
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(c);

    if(Wire.endTransmission() != 0)
        return false;

    return true;
}

bool AtlasOem::write_short(char reg, uint16_t s)
{
    i2c_data.value = s;

    Wire.beginTransmission(address);
    Wire.write(reg);

    Wire.write(i2c_data.bytes[1]);
    Wire.write(i2c_data.bytes[0]);

    if(Wire.endTransmission() != 0)
        return false;

    return true;
}

bool AtlasOem::write_long(char reg, uint32_t l)
{
    i2c_data.value = l;

    Wire.beginTransmission(address);
    Wire.write(reg);

    Wire.write(i2c_data.bytes[3]);
    Wire.write(i2c_data.bytes[2]);
    Wire.write(i2c_data.bytes[1]);
    Wire.write(i2c_data.bytes[0]);

    if(Wire.endTransmission() != 0)
        return false;

    return true;
}

// reads at most 4 bytes
bool AtlasOem::read_bytes(char reg, unsigned char n, uint32_t timeout)
{
    i2c_data.value = 0;

    Wire.beginTransmission(address);
    Wire.write(reg);

    if (Wire.endTransmission() == 0)
    {
        bool read_ok = false;
        uint32_t start = millis();
        Wire.requestFrom(address, n);
        while (millis() - start < timeout)
        {
            if (Wire.available() == n)
            {
                for (int i = n-1; i >= 0; i--)
                {
                    i2c_data.bytes[i] = Wire.read();
                }
                read_ok = true;
                break;
            }
            delay(10);
        }
        Wire.endTransmission();
        return read_ok;
    }

    return false;
}

bool AtlasOem::read_byte(char reg, uint32_t timeout)
{
    return read_bytes(reg, 1, timeout);
}

uint8_t AtlasOem::checkSensorType()
{
    read_byte(ATLASOEM_DEVICE_TYPE);

    return i2c_data.value;
}

uint8_t AtlasOem::getFirmwareVersion()
{
    read_byte(ATLASOEM_DEVICE_TYPE);
    return i2c_data.value;
}

bool AtlasOem::getAddressLock()
{
    read_byte(ATLASOEM_ADDRESS_LOCK);
    return i2c_data.value;
}

void AtlasOem::setAddressLock(bool lock)
{
    if (lock)
    {
        write_byte(ATLASOEM_ADDRESS_LOCK, 1);
    }
    else
    {
        write_byte(ATLASOEM_ADDRESS_LOCK, 0x55);
        write_byte(ATLASOEM_ADDRESS_LOCK, 0xAA);
    }
}

void AtlasOem::setAddress(uint8_t address)
{
    if (address > 0 && address < 128)
    {
        if (getAddressLock())
        {
            setAddressLock(false);
        }
        write_byte(ATLASOEM_ADDRESS, address);

        this->address = address;
    }
}

uint8_t AtlasOem::getInterruptControl()
{
    read_byte(ATLASOEM_INT_CTRL);
    return i2c_data.value;
}

void AtlasOem::setInterruptControl(uint8_t ctrl)
{
    write_byte(ATLASOEM_INT_CTRL, ctrl);
}

bool AtlasOem::ledEnabled()
{
    read_byte(ATLASOEM_LED_CTRL);
    return i2c_data.value;
}

void AtlasOem::setLed(bool status)
{
    write_byte(ATLASOEM_LED_CTRL, status);
}

uint8_t AtlasOem::hibernating()
{
    read_byte(ATLASOEM_ACTIVE);
    return i2c_data.value;
}

void AtlasOem::hibernate()
{
    write_byte(ATLASOEM_ACTIVE, 0);
}

void AtlasOem::activate()
{
    write_byte(ATLASOEM_ACTIVE, 1);
}

bool AtlasOem::readingAvailable()
{
    read_byte(ATLASOEM_NEW_READING);
    return i2c_data.value;
}

void AtlasOem::clearReading()
{
    write_byte(ATLASOEM_NEW_READING, 0);
}

float AtlasOem::read()
{
    return -101;
}

float AtlasOem::sampleAndRead(bool sleep)
{
    clearReading();

    if (sleep)
        {
            esp_sleep_enable_timer_wakeup(sampleDelay * ((uint64_t)1000));
            esp_light_sleep_start();
            esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
            delay(10);
        }
    else
        {
            delay(sampleDelay);
        }

    float res = -100;
    auto start = millis();
    while(millis() - start < 1000)
        {
            if (readingAvailable())
                {
                    res = read();
                    break;
                }
            delay(100);
        }
    return res;
}
