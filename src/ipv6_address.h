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

#ifndef IPV6_ADDRESS_H
#define IPV6_ADDRESS_H

#define IPV6_ADDRESS_SIZE 16
#define IPV6_MAX_STR_LEN 46 //includes null, longest RFC 5952 text form

#define IPV6_FORMAT "%02hhx%02hhx:%02hhx%02hhx:%02hhx%02hhx:%02hhx%02hhx:" \
    "%02hhx%02hhx:%02hhx%02hhx:%02hhx%02hhx:%02hhx%02hhx"
#define IPV6_VARS(var)  (var)[0],(var)[1],(var)[2],(var)[3], \
    (var)[4],(var)[5],(var)[6],(var)[7], \
    (var)[8],(var)[9],(var)[10],(var)[11], \
    (var)[12],(var)[13],(var)[14],(var)[15]



#include "common.h"


class IPv6Address
{
    uint8_t ipAddr[IPV6_ADDRESS_SIZE];

    public:

    IPv6Address();

    void Zero();

    std::string ToString(void) const;

    // Text form constrained to maxLen characters. Returns the normal
    // compressed form when it fits; otherwise keeps the longest prefix and
    // suffix and marks the omitted middle with "..".
    std::string ToAbbrevString(uint32_t maxLen) const;

    Status_t FromString(const char *const str);

    // Limited convenience accessor: returns only the first four bytes of the
    // 128-bit address (in network byte order). Use ToByteArray() to obtain
    // the complete address.
    uint32_t ToUint32(void) const;

    void FromUint32(uint32_t val);

    void FromByteArray(const uint8_t * const pArray);

    void ToByteArray(uint8_t * const pArray) const;

    IPv6Address(const IPv6Address& other) = default;
    IPv6Address& operator=(const IPv6Address& other);

    IPv6Address& operator=(uint32_t val);

    bool operator==(const IPv6Address& other) const;

    bool operator!=(const IPv6Address& other) const;

    bool operator<(const IPv6Address& other) const;
    bool operator>(const IPv6Address& other) const;
    bool operator>=(const IPv6Address& other) const;
    bool operator<=(const IPv6Address& other) const;
};

#endif