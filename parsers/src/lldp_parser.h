/*
The MIT License (MIT)

Copyright (c) 2024 David Verbree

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

#ifndef LLDP_PARSER_H
#define LLDP_PARSER_H

#include "common.h"
#include <cstring>
#include <string>
#include <vector>

#include "ipv4_address.h"

#define LLDP_HDR_MIN_LEN_B 2

// LLDP TLV types (IEEE 802.1AB).
enum LLDPTlvType_e : uint8_t
{
    LLDP_TLV_END               = 0,
    LLDP_TLV_CHASSIS_ID        = 1,
    LLDP_TLV_PORT_ID           = 2,
    LLDP_TLV_TTL               = 3,
    LLDP_TLV_PORT_DESCRIPTION  = 4,
    LLDP_TLV_SYSTEM_NAME       = 5,
    LLDP_TLV_SYSTEM_DESCRIPTION = 6,
    LLDP_TLV_SYSTEM_CAPABILITIES = 7,
    LLDP_TLV_MANAGEMENT_ADDRESS = 8,
    LLDP_TLV_ORGANIZATIONALLY_SPECIFIC = 127
};

struct LLDPParser
{
    bool isValid;

    // Chassis ID / Port ID: a subtype byte followed by the identifier value.
    uint8_t chassisIdSubtype;
    std::vector<uint8_t> chassisId;

    uint8_t portIdSubtype;
    std::vector<uint8_t> portId;

    uint16_t ttlS;

    std::string portDescription;
    std::string systemName;
    std::string systemDescription;

    bool hasSystemCapabilities;
    uint16_t systemCapabilities;
    uint16_t enabledCapabilities;

    bool hasManagementAddress;
    uint8_t mgmtAddressSubtype;
    IPv4Address mgmtIPv4Address; // Only set when the subtype is IPv4 (1).
    uint8_t mgmtInterfaceSubtype;
    uint32_t mgmtInterfaceNumber;

    uint16_t orgSpecificTlvCount;
    uint16_t unknownTlvCount;

    LLDPParser()
    {
        Clear();
    }

    void Clear(void)
    {
        isValid = false;
        chassisIdSubtype = 0;
        chassisId.clear();
        portIdSubtype = 0;
        portId.clear();
        ttlS = 0;
        portDescription.clear();
        systemName.clear();
        systemDescription.clear();
        hasSystemCapabilities = false;
        systemCapabilities = 0;
        enabledCapabilities = 0;
        hasManagementAddress = false;
        mgmtAddressSubtype = 0;
        mgmtIPv4Address = 0;
        mgmtInterfaceSubtype = 0;
        mgmtInterfaceNumber = 0;
        orgSpecificTlvCount = 0;
        unknownTlvCount = 0;
    }

    bool IsEqual(const LLDPParser &pOther)
    {
        if(isValid != pOther.isValid)
        {
            return false;
        }
        if(!isValid)
        {
            return true;
        }
        return (chassisIdSubtype == pOther.chassisIdSubtype) &&
            (chassisId == pOther.chassisId) &&
            (portIdSubtype == pOther.portIdSubtype) &&
            (portId == pOther.portId) &&
            (ttlS == pOther.ttlS) &&
            (systemName == pOther.systemName) &&
            (portDescription == pOther.portDescription) &&
            (hasSystemCapabilities == pOther.hasSystemCapabilities) &&
            (!hasSystemCapabilities ||
                ((systemCapabilities == pOther.systemCapabilities) &&
                (enabledCapabilities == pOther.enabledCapabilities)));
    }

    Status_t Parse(const uint8_t *const pLLDPPayload, uint32_t lldpPayloadLen);

    std::string ToString(void);
};


std::string LLDPIdToString(uint8_t subtype, const std::vector<uint8_t> &id);

#endif