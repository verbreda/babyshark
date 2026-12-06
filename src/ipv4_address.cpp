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

#include "ipv4_address.h"
#include <cstring>
#include <cstdio>
#include "mac_address.h"

IPv4Address::IPv4Address()
{
    Zero();
}
IPv4Address::IPv4Address(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3)
{
    ipAddr[0] = b0;
    ipAddr[1] = b1;
    ipAddr[2] = b2;
    ipAddr[3] = b3;
}

std::string IPv4Address::ToString() const
{
    char str[IPV4_MAX_STR_LEN];
    snprintf(str, sizeof(str), IPV4_FORMAT, IPV4_VARS(ipAddr));
    return std::string(str);
}

void IPv4Address::Zero()
{
    memset(ipAddr, 0, IPV4_ADDRESS_SIZE);
}

bool IPv4Address::IsMulticast(void) const
{
    if((ipAddr[0] & 0xe0) == 0xe0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

MACAddress IPv4Address::ToMulticastMac(void) const
{
    uint8_t newMac[MAC_ADDRESS_SIZE];
    newMac[0] = 0x01;
    newMac[1] = 0x00;
    newMac[2] = 0x5E;
    newMac[3] = ipAddr[1] & 0x7F;
    newMac[4] = ipAddr[2];
    newMac[5] = ipAddr[3];
    return MACAddress(newMac);
}

Status_t IPv4Address::FromString(const char * const str)
{
    if((str == NULL) || (str[0] == '\0'))
    {
        return STATUS_ERROR;
    }

    unsigned int octet[IPV4_ADDRESS_SIZE] = {0, 0, 0, 0};
    int consumed = -1;

    if((4 == sscanf(str, "%u.%u.%u.%u%n",
        &octet[0], &octet[1], &octet[2], &octet[3], &consumed)) &&
        (consumed == (int)strlen(str)))
    {
        for(uint32_t i = 0; i < IPV4_ADDRESS_SIZE; i++)
        {
            if(octet[i] > 255)
            {
                return STATUS_ERROR;
            }
        }

        uint8_t addrTmp[IPV4_ADDRESS_SIZE];
        for(uint32_t i = 0; i < IPV4_ADDRESS_SIZE; i++)
        {
            addrTmp[i] = (uint8_t)octet[i];
        }
        memcpy(ipAddr, addrTmp, IPV4_ADDRESS_SIZE);
        return STATUS_OK;
    }

    return STATUS_ERROR;
}

uint32_t IPv4Address::ToUint32(void) const
{
    return PACK_U32_ARR(ipAddr, 0);
}


void IPv4Address::FromUint32(uint32_t val)
{
    UNPACK_U32_ARR(ipAddr, 0, val);
}

void IPv4Address::FromByteArray(const uint8_t * const pArray)
{
    if(pArray != NULL)
    {
        memcpy(ipAddr, pArray, IPV4_ADDRESS_SIZE);
    }
}

void IPv4Address::ToByteArray(uint8_t * const pArray) const
{
    memcpy(pArray, ipAddr, IPV4_ADDRESS_SIZE);
}

IPv4Address& IPv4Address::operator=(const IPv4Address& other)
{
    if(this != &other)
    {
        memcpy(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE);
    }
    return *this;
}

IPv4Address& IPv4Address::operator=(uint32_t val)
{
    FromUint32(val);
    return *this;
}

bool IPv4Address::operator==(const IPv4Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE)==0);
}

bool IPv4Address::operator!=(const IPv4Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE)!=0);
}

bool IPv4Address::operator<(const IPv4Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE) < 0);
}

bool IPv4Address::operator>(const IPv4Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE) > 0);
}

bool IPv4Address::operator>=(const IPv4Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE) >= 0);
}

bool IPv4Address::operator<=(const IPv4Address& other) const
{
    return (memcmp(ipAddr, other.ipAddr, IPV4_ADDRESS_SIZE) <= 0);
}