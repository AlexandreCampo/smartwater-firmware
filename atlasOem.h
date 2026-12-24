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

#ifndef ATLASOEM_H_
#define ATLASOEM_H_

#include <Arduino.h>

// common registers
#define ATLASOEM_DEVICE_TYPE                   0x00
#define ATLASOEM_VERSION                       0x01

#define ATLASOEM_ADDRESS_LOCK                  0x02
#define ATLASOEM_ADDRESS                       0x03

#define ATLASOEM_INT_CTRL                      0x04
#define ATLASOEM_LED_CTRL                      0x05
#define ATLASOEM_ACTIVE                        0x06
#define ATLASOEM_NEW_READING                   0x07

// common definitions
#define ATLASOEM_DEVICE_PH                       1
#define ATLASOEM_DEVICE_ORP                      2
#define ATLASOEM_DEVICE_DO                       3
#define ATLASOEM_DEVICE_EC                       4
#define ATLASOEM_DEVICE_TEMP                     5

#define ATLASOEM_DISABLED_INTERRUPT            0
#define ATLASOEM_HIGH_ON_INTERRUPT             2
#define ATLASOEM_LOW_ON_INTERRUPT              4
#define ATLASOEM_CHANGE_ON_INTERRUPT           8

typedef union
{
    uint32_t value;
    uint8_t bytes[4];
} AtlasOemLongBytes;

class AtlasOem
{
 public:
  AtlasOem();
  void begin(char address);
  void begin();

  uint8_t checkSensorType();
  uint8_t getFirmwareVersion();

  bool getAddressLock();
  void setAddressLock(bool lock);
  void setAddress(uint8_t address);

  uint8_t getInterruptControl();
  void setInterruptControl(uint8_t ctrl);

  bool ledEnabled();
  void setLed(bool status);

  uint8_t hibernating();
  void hibernate();
  void activate();

  bool readingAvailable();
  void clearReading();

  virtual float read();
  float sampleAndRead(bool sleep = false);

protected:
  bool write_byte(char reg, char c);
  bool write_short(char reg, uint16_t s);
  bool write_long(char reg, uint32_t l);
  bool read_bytes(char reg, unsigned char n, uint32_t timeout = 500);
  bool read_byte(char reg, uint32_t timeout = 500);

  unsigned char address;
  AtlasOemLongBytes i2c_data;
  int sampleDelay = 470;
};

#endif // ATLASOEM_H_
