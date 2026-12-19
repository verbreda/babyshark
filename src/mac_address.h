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

#ifndef MAC_ADDRESS_H
#define MAC_ADDRESS_H

#define MAC_ADDRESS_SIZE 6
#define MAC_ADDRESS_STR_LEN 18 //includes null

#define MAC_FORMAT1 "%02hhx-%02hhx-%02hhx-%02hhx-%02hhx-%02hhx"
#define MAC_FORMAT2 "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx"
#define MAC_FORMAT3 "%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx"

#define MAC_VARS(var) (var)[0],(var)[1],(var)[2],(var)[3],(var)[4],(var)[5]



#include "common.h"


class MACAddress
{
    uint8_t m_macAddr[MAC_ADDRESS_SIZE];

    public:

    explicit MACAddress();
    explicit MACAddress(const uint8_t *pByteArray);
    explicit MACAddress(const char * const str);

    void Zero();
    bool IsZero() const;

    std::string ToString(void) const;

    Status_t FromString(const char *const str);

    void ToByteArray(uint8_t * const pArray) const;

    void FromByteArray(const uint8_t * const pArray);

    MACAddress(const MACAddress& other) = default;
    MACAddress& operator=(const MACAddress& other);

    bool operator==(const MACAddress& other) const;

    bool operator!=(const MACAddress& other) const;

    bool operator<(const MACAddress& other) const;
    bool operator>(const MACAddress& other) const;
    bool operator>=(const MACAddress& other) const;
    bool operator<=(const MACAddress& other) const;
};

#endif