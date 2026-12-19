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

#include "mac_address.h"
#include <cstring>
#include <cstdio>

MACAddress::MACAddress()
{
    Zero();
}
MACAddress::MACAddress(const uint8_t *pByteArray)
{
    Zero();
    if(pByteArray != NULL)
    {
        FromByteArray(pByteArray);
    }
}

MACAddress::MACAddress(const char * const str)
{
    Zero();
    if(FromString(str) != STATUS_OK)
    {
        Zero();
    }
}

void MACAddress::Zero()
{
    memset(m_macAddr, 0, MAC_ADDRESS_SIZE);
}

bool MACAddress::IsZero() const
{
    MACAddress zero;
    return (zero == *this);
}

std::string MACAddress::ToString(void) const
{
    char str[MAC_ADDRESS_STR_LEN];
    snprintf(str, sizeof(str), MAC_FORMAT1, MAC_VARS(m_macAddr));
    return std::string(str);
}

Status_t MACAddress::FromString(const char * const str)
{
    if((str == NULL) || (str[0] == '\0'))
    {
        return STATUS_ERROR;
    }

    uint8_t addrTmp[MAC_ADDRESS_SIZE];
    int consumed = -1;
    int strLen = (int)strlen(str);

    consumed = -1;
    if((6 == sscanf(str, MAC_FORMAT1 "%n",
        &addrTmp[0], &addrTmp[1], &addrTmp[2],
        &addrTmp[3], &addrTmp[4], &addrTmp[5], &consumed)) &&
        (consumed == strLen))
    {
        memcpy(m_macAddr, addrTmp, MAC_ADDRESS_SIZE);
        return STATUS_OK;
    }

    consumed = -1;
    if((6 == sscanf(str, MAC_FORMAT2 "%n",
        &addrTmp[0], &addrTmp[1], &addrTmp[2],
        &addrTmp[3], &addrTmp[4], &addrTmp[5], &consumed)) &&
        (consumed == strLen))
    {
        memcpy(m_macAddr, addrTmp, MAC_ADDRESS_SIZE);
        return STATUS_OK;
    }

    consumed = -1;
    if((6 == sscanf(str, MAC_FORMAT3 "%n",
        &addrTmp[0], &addrTmp[1], &addrTmp[2],
        &addrTmp[3], &addrTmp[4], &addrTmp[5], &consumed)) &&
        (consumed == strLen))
    {
        memcpy(m_macAddr, addrTmp, MAC_ADDRESS_SIZE);
        return STATUS_OK;
    }

    return STATUS_ERROR;
}

void MACAddress::FromByteArray(const uint8_t * const pArray)
{
    if(pArray != NULL)
    {
        memcpy(m_macAddr, pArray, MAC_ADDRESS_SIZE);
    }
}

void MACAddress::ToByteArray(uint8_t * const pArray) const
{
    memcpy(pArray, m_macAddr, MAC_ADDRESS_SIZE);
}

MACAddress& MACAddress::operator=(const MACAddress& other)
{
    if(this != &other)
    {
        memcpy(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE);
    }
    return *this;
}

bool MACAddress::operator==(const MACAddress& other) const
{
    return (memcmp(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE)==0);
}

bool MACAddress::operator!=(const MACAddress& other) const
{
    return (memcmp(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE)!=0);
}


bool MACAddress::operator<(const MACAddress& other) const
{
    return (memcmp(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE) < 0);
}

bool MACAddress::operator>(const MACAddress& other) const
{
    return (memcmp(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE) > 0);
}

bool MACAddress::operator>=(const MACAddress& other) const
{
    return (memcmp(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE) >= 0);
}

bool MACAddress::operator<=(const MACAddress& other) const
{
    return (memcmp(m_macAddr, other.m_macAddr, MAC_ADDRESS_SIZE) <= 0);
}