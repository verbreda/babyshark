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

#include "ipv6_address.h"
#include <arpa/inet.h>
#include <cstring>
#include <cstdio>
#include <sstream>

IPv6Address::IPv6Address()
{
    Zero();
}

std::string IPv6Address::ToString(void) const
{
    std::stringstream ss;

    uint16_t addr16[8];
    for(int i = 0; i < IPV6_ADDRESS_SIZE; i+=2)
    {
        addr16[i/2] = PACK_U16_ARR(ipAddr, i);
    }

    // RFC 5952: compress the longest run of at least two zero groups; on a
    // tie use the first run. A single zero group is always printed in full.
    int longestZeroCnt = 0;
    int longestZeroStartIdx = -1;

    for(int i = 0; i < 8;)
    {
        if(addr16[i] == 0)
        {
            int runStart = i;
            while((i < 8) && (addr16[i] == 0))
            {
                i++;
            }

            int runLen = i - runStart;
            if(runLen > longestZeroCnt)
            {
                longestZeroCnt = runLen;
                longestZeroStartIdx = runStart;
            }
        }
        else
        {
            i++;
        }
    }

    if(longestZeroCnt < 2)
    {
        longestZeroCnt = 0;
        longestZeroStartIdx = -1;
    }

    ss << std::hex;
    for(int i = 0; i < 8; i++)
    {
        if(i == longestZeroStartIdx)
        {
            ss << "::";
            i += (longestZeroCnt - 1);
            continue;
        }

        if((i > 0) && (i != longestZeroStartIdx + longestZeroCnt))
        {
            ss << ":";
        }
        ss << addr16[i];
    }

    return ss.str();
}

std::string IPv6Address::ToAbbrevString(uint32_t maxLen) const
{
    std::string full = ToString();
    if(maxLen == 0)
    {
        return "";
    }
    if(full.length() <= maxLen)
    {
        return full;
    }
    if(maxLen <= 2)
    {
        return full.substr(0, maxLen);
    }

    // Cut only at group boundaries so a group is never split in half, and mark
    // the omitted middle with "..". Using "::" here would claim the elided
    // groups are zero, which they are not.
    const std::string marker = "..";

    // Prefer the longest surviving prefix, then the longest suffix: the prefix
    // identifies the network and is the more useful part to keep.
    for(size_t prefixLen = full.length() - 1; prefixLen > 0; prefixLen--)
    {
        // A prefix must end exactly on a group boundary, not on a ':' that is
        // part of a "::" run.
        if((full[prefixLen] != ':') || (full[prefixLen - 1] == ':'))
        {
            continue;
        }

        for(size_t suffixStart = prefixLen + 1; suffixStart < full.length();
            suffixStart++)
        {
            // A suffix must start at the beginning of a group.
            if((full[suffixStart - 1] != ':') || (full[suffixStart] == ':'))
            {
                continue;
            }

            size_t length = prefixLen + marker.length() +
                (full.length() - suffixStart);
            if(length <= maxLen)
            {
                return full.substr(0, prefixLen) + marker +
                    full.substr(suffixStart);
            }
        }
    }

    // Very narrow fields have no room for a group boundary.
    return full.substr(0, maxLen);
}

void IPv6Address::Zero()
{
    memset(ipAddr, 0, IPV6_ADDRESS_SIZE);
}

Status_t IPv6Address::FromString(const char * const str)
{
    if((str == NULL) || (str[0] == '\0'))
    {
        return STATUS_ERROR;
    }

    uint8_t addrTmp[IPV6_ADDRESS_SIZE] = {0};

    // Standard notation, including "::" compression and IPv4-embedded forms.
    if(inet_pton(AF_INET6, str, addrTmp) == 1)
    {
        memcpy(ipAddr, addrTmp, IPV6_ADDRESS_SIZE);
        return STATUS_OK;
    }

    // Legacy saved configurations used four hex digits per 16-bit group.
    // The format covers all eight groups (16 bytes); every byte must be
    // written or the copied address would contain uninitialized data.
    int consumed = -1;
    if((16 == sscanf(str, IPV6_FORMAT "%n",
        &addrTmp[0], &addrTmp[1], &addrTmp[2], &addrTmp[3],
        &addrTmp[4], &addrTmp[5], &addrTmp[6], &addrTmp[7],
        &addrTmp[8], &addrTmp[9], &addrTmp[10], &addrTmp[11],
        &addrTmp[12], &addrTmp[13], &addrTmp[14], &addrTmp[15],
        &consumed)) &&
        (consumed == (int)strlen(str)))
    {
        memcpy(ipAddr, addrTmp, IPV6_ADDRESS_SIZE);
        return STATUS_OK;
    }

    return STATUS_ERROR;
}

uint32_t IPv6Address::ToUint32(void) const
{
    return PACK_U32_ARR(ipAddr, 0);
}

void IPv6Address::FromUint32(uint32_t val)
{
    UNPACK_U32_ARR(ipAddr, 0, val);
}

void IPv6Address::FromByteArray(const uint8_t * const pArray)
{
    memcpy(ipAddr, pArray, IPV6_ADDRESS_SIZE);
}

void IPv6Address::ToByteArray(uint8_t * const pArray) const
{
    memcpy(pArray, ipAddr, IPV6_ADDRESS_SIZE);
}

IPv6Address& IPv6Address::operator=(const IPv6Address& other)
{
    if(this != &other)
    {
        memcpy(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE);
    }
    return *this;
}

IPv6Address& IPv6Address::operator=(uint32_t val)
{
    FromUint32(val);
    return *this;
}

bool IPv6Address::operator==(const IPv6Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE)==0);
}

bool IPv6Address::operator!=(const IPv6Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE)!=0);
}

bool IPv6Address::operator<(const IPv6Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE) < 0);
}

bool IPv6Address::operator>(const IPv6Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE) > 0);
}

bool IPv6Address::operator>=(const IPv6Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE) >= 0);
}

bool IPv6Address::operator<=(const IPv6Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV6_ADDRESS_SIZE) <= 0);
}