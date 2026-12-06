/*
The MIT License (MIT)

Copyright (c) 2023 David Verbree

Permission is hereby granted, free of charge, to any person obtaining a copy of 
this software and associated documentation files (the "Software"), to deal in 
the Software without restriction, including without limitation the rights to 
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so, 
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all 
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR 
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, 
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE 
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER 
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, 
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE 
SOFTWARE.
*/

/* AI-assisted: portions of this file were generated or modified with AI
   assistance (OpenCode / Big Pickle) and reviewed by the maintainer. All such
   portions are licensed under the MIT License above. See AI_USAGE.md. */

#ifndef IPV4_ADDRESS_H
#define IPV4_ADDRESS_H

#define IPV4_ADDRESS_SIZE 4
#define IPV4_MAX_STR_LEN 16 //includes null

#define IPV4_FORMAT "%hhu.%hhu.%hhu.%hhu"
#define IPV4_VARS(var)  (var)[0],(var)[1],(var)[2],(var)[3]

#include "common.h"
#include <string>
#include "mac_address.h"


class IPv4Address
{
    uint8_t ipAddr[IPV4_ADDRESS_SIZE];

    public:

    IPv4Address();
    IPv4Address(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);

    void Zero();

    std::string ToString() const;

    Status_t FromString(const char *const str);

    uint32_t ToUint32(void) const;

    void FromUint32(uint32_t val);

    void FromByteArray(const uint8_t * const pArray);

    void ToByteArray(uint8_t * const pArray) const;

    IPv4Address(const IPv4Address& other) = default;
    IPv4Address& operator=(const IPv4Address& other);

    IPv4Address& operator=(uint32_t val);

    bool operator==(const IPv4Address& other) const;

    bool operator!=(const IPv4Address& other) const;

    bool operator<(const IPv4Address& other) const;
    bool operator>(const IPv4Address& other) const;
    bool operator>=(const IPv4Address& other) const;
    bool operator<=(const IPv4Address& other) const;

    bool IsMulticast(void) const;

    MACAddress ToMulticastMac(void) const;
};

#endif