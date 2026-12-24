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

// Based on the drivers of Rob Tillaart and Hideaki Tai (MIT license):
// https://github.com/RobTillaart/TCA9555
// https://github.com/hideakitai/TCA9534


#pragma once
#ifndef ARDUINO_TCA9555_H
#define ARDUINO_TCA9555_H

#include <Arduino.h>
#include <Wire.h>

class TCA9555
{
    uint8_t I2C_ADDR = 0b0100000;

    TwoWire* wire;
    uint8_t sts;
    int8_t count;

    // mirrored registers
    uint8_t mirroredRegisters[8];

public:

    enum class Reg { INPUT_PORT0, INPUT_PORT1, OUTPUT_PORT0, OUTPUT_PORT1, POLARITY0, POLARITY1, CONFIG0, CONFIG1 };
    enum class Config { OUT, IN };
    enum class Polarity { ORIGINAL, INVERSE };
    enum Level { L = 0x0000, H = 0xFFFF };

    uint8_t begin()
    {
        // set default values for mirrored registers
        memset(&mirroredRegisters[(uint8_t)Reg::OUTPUT_PORT0], 0xFF, 2);
        memset(&mirroredRegisters[(uint8_t)Reg::POLARITY0], 0xFF, 2);
        memset(&mirroredRegisters[(uint8_t)Reg::CONFIG0], 0xFF, 2);

        // check connection
        for (int i = 0; i < 10; i++)
            {
                delay(25);
                if (isConnected())
                    {
                        // set all outputs low by default
                        if (digitalWrite(0x0000))
                            {
                                return pinMode(0x0000);
                            }
                    }
#ifdef AR_DEBUG
                else
                    {
                        Serial.println("TCA9555: I2C Error, device not responding");
                    }
#endif
            }
        return false;
    }

    void attach(TwoWire& w) { wire = &w; }

    void setDeviceAddress(const uint8_t addr) { I2C_ADDR = addr; }

    bool isConnected()
    {
        wire->beginTransmission(I2C_ADDR);
        sts = wire->endTransmission();
        return (sts == 0);
    }

    uint8_t digitalRead(const uint8_t pin)
    {
        uint8_t res = 0;

        if (pin < 8)
            {
                res = readBit(I2C_ADDR, (uint8_t)Reg::INPUT_PORT0, pin);
            }
        else
            {
                res = readBit(I2C_ADDR, (uint8_t)Reg::INPUT_PORT1, pin - 8);
            }

        return res;
    }

    uint16_t digitalRead()
    {
        uint16_t reg;
        readBytes(I2C_ADDR, (uint8_t)Reg::INPUT_PORT0, 2, (uint8_t*)&reg);
        return reg;
    }

    uint8_t digitalWrite(const uint8_t pin, const uint8_t value)
    {
        uint8_t res = 0;
        uint8_t v = (value == LOW) ? Level::L : Level::H;

        if (pin < 8)
            {
                res = writeBit(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT0, pin, v);
            }
        else
            {
                res = writeBit(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT1, pin - 8, v);
            }

        return res;
    }

    uint8_t digitalWrite(const uint16_t v)
    {
        return writeBytes(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT0, 2, (uint8_t*)&v);
    }

    uint16_t digitalWrite()
    {
        uint16_t res;
        readBytes(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT0, 2, (uint8_t*)&res);
        return res;
    }

    uint8_t polarity(const uint8_t pin, const Polarity pol)
    {
        uint8_t res = 0;

        if (pin < 8)
            {
                res = writeBit(I2C_ADDR, (uint8_t)Reg::POLARITY0, pin, (uint8_t)pol);
            }
        else
            {
                res = writeBit(I2C_ADDR, (uint8_t)Reg::POLARITY1, pin - 8, (uint8_t)pol);
            }

        return res;
    }

    uint8_t polarity(const Polarity pol)
    {
        uint16_t d = (pol == Polarity::ORIGINAL) ? 0x0000 : 0xFFFF;
        return writeBytes(I2C_ADDR, (uint8_t)Reg::POLARITY0, 2, (uint8_t*)&d);
    }

    uint16_t polarity()
    {
        uint16_t res = 0;
        readBytes(I2C_ADDR, (uint8_t)Reg::POLARITY0, 2, (uint8_t*)&res);
        return res;
    }

    uint8_t pinMode(const uint8_t pin, const uint8_t mode)
    {
        uint8_t res = 0;
        uint8_t v = (mode == OUTPUT) ? 0x00 : 0x01;

        if (pin < 8)
            {
                res = writeBit(I2C_ADDR, (uint8_t)Reg::CONFIG0, pin, (uint8_t)v);
            }
        else
            {
                res = writeBit(I2C_ADDR, (uint8_t)Reg::CONFIG1, pin - 8, (uint8_t)v);
            }

        return res;
    }

    uint8_t pinMode(uint16_t mode)
    {
        return writeBytes(I2C_ADDR, (uint8_t)Reg::CONFIG0, 2, (uint8_t*)&mode);
    }

    uint16_t pinMode()
    {
        uint16_t res = 0;
        readBytes(I2C_ADDR, (uint8_t)Reg::CONFIG0, 2, (uint8_t*)&res);
        return res;
    }

    uint8_t status() const { return sts; }
    int8_t bytesRead() const { return count; }


private:

    uint8_t readBit(uint8_t dev, uint8_t reg, uint8_t bit)
    {
        uint8_t b = readByte(dev, reg);
        b &= (1 << bit);
        return b;
    }

    uint8_t readByte(uint8_t dev, uint8_t reg)
    {
        uint8_t data;
        readBytes(dev, reg, 1, &data);
        return data;
    }

    int8_t readBytes(uint8_t dev, uint8_t reg, uint8_t size, uint8_t *data)
    {
        count = 0;
        for (int trials = 0; trials < 5; trials++)
            {
                wire->beginTransmission(dev);
                wire->write(reg);
                sts = wire->endTransmission();
                if (sts == 0)
                    {
                        wire->requestFrom(dev, size);
                        while (wire->available()) data[count++] = wire->read();
                        return count;
                    }
#ifdef AR_DEBUG
                Serial.println("TCA9555: I2C Error while reading bytes from register " + String((int)reg));
#endif

                delay(10);
            }

        return count;
    }

    bool writeBit(uint8_t dev, uint8_t reg, uint8_t bit, uint8_t data)
    {
        uint8_t b = mirroredRegisters[reg]; // does not propagate errors to the state of the expander
        b = (data != 0) ? (b | (1 << bit)) : (b & ~(1 << bit));
        return writeByte(dev, reg, b);
    }

    bool writeByte(uint8_t dev, uint8_t reg, uint8_t data)
    {
        return writeBytes(dev, reg, 1, &data);
    }

    bool writeBytes(uint8_t dev, uint8_t reg, uint8_t size, uint8_t* data)
    {
        for (int trials = 0; trials < 5; trials++)
            {
                wire->beginTransmission(dev);
                wire->write(reg);
                for (uint8_t i = 0; i < size; i++)
                    wire->write(data[i]);
                sts = wire->endTransmission();

                if (sts == 0)
                    {
                        memcpy(&mirroredRegisters[reg], data, size);
                        return true;
                    }
#ifdef AR_DEBUG
                Serial.println("TCA9555: I2C Error while writing bytes from register " + String((int)reg));
#endif
                delay(10);
            }
        return false;
    }
};


#endif // TCA9555_H
