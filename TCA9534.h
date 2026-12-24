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
#ifndef ARDUINO_TCA9534_H
#define ARDUINO_TCA9534_H

#include <Arduino.h>
#include <Wire.h>

class TCA9534
{
    uint8_t I2C_ADDR = 0b0100000;

    TwoWire* wire;
    uint8_t sts;
    int8_t count;

    // mirrored registers
    uint8_t mirroredRegisters[4];

public:

    enum class Reg { INPUT_PORT, OUTPUT_PORT, POLARITY, CONFIG };
    enum class Config { OUT, IN };
    enum class Polarity { ORIGINAL, INVERSE };
    enum Level { L = 0x00, H = 0xFF };

    uint8_t begin()
    {
        // set default values for mirrored registers
        mirroredRegisters[(uint8_t)Reg::OUTPUT_PORT] = 0xFF;
        mirroredRegisters[(uint8_t)Reg::POLARITY] = 0x00;
        mirroredRegisters[(uint8_t)Reg::CONFIG] = 0xFF;

        // check connection
        for (int i = 0; i < 10; i++)
            {
                delay(25);
                if (isConnected())
                    {
                        // set all outputs low by default
                        if (digitalWrite(0x00))
                            {
                                return pinMode(0x00);
                            }
                    }
#ifdef AR_DEBUG
                else
                    {
                        Serial.println("TCA9534: I2C Error, device not responding");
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
        return readBit(I2C_ADDR, (uint8_t)Reg::INPUT_PORT, pin);
    }

    uint8_t digitalRead()
    {
        return readByte(I2C_ADDR, (uint8_t)Reg::INPUT_PORT);
    }

    uint8_t digitalWrite(const uint8_t pin, const uint8_t value)
    {
        uint8_t v = (value == LOW) ? Level::L : Level::H;

        return writeBit(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT, pin, v);
    }

    uint8_t digitalWrite(const uint8_t v)
    {
        return writeByte(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT, v);
    }

    uint8_t digitalWrite()
    {
        return readByte(I2C_ADDR, (uint8_t)Reg::OUTPUT_PORT);
    }

    uint8_t polarity(const uint8_t pin, const Polarity pol)
    {
        return writeBit(I2C_ADDR, (uint8_t)Reg::POLARITY, pin, (uint8_t)pol);
    }

    uint8_t polarity(const Polarity pol)
    {
        uint8_t d = (pol == Polarity::ORIGINAL) ? 0x00 : 0xFF;
        return writeByte(I2C_ADDR, (uint8_t)Reg::POLARITY, d);
    }

    uint8_t polarity()
    {
        return readByte(I2C_ADDR, (uint8_t)Reg::POLARITY);
    }

    uint8_t pinMode(const uint8_t pin, const uint8_t mode)
    {
        uint8_t v = (mode == OUTPUT) ? 0x00 : 0x01;

        return writeBit(I2C_ADDR, (uint8_t)Reg::CONFIG, pin, v);
    }

    uint8_t pinMode(uint8_t mode)
    {
        return writeByte(I2C_ADDR, (uint8_t)Reg::CONFIG, mode);
    }

    uint16_t pinMode()
    {
        return readByte(I2C_ADDR, (uint8_t)Reg::CONFIG);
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
                Serial.println("TCA9534: I2C Error while reading bytes from register " + String((int)reg));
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
                Serial.println("TCA9534: I2C Error while writing bytes from register " + String((int)reg));
#endif
                delay(10);
            }
        return false;
    }
};

#endif // ARDUINO_TCA9534_H
