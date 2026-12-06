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

#include "lldp_parser.h"
#include "parser.h"
#include "ipv4_parser.h" // IPV4_ADDRESS_LEN_B
#include "eth_parser.h" // ETH_ADDR_LEN_B and MACAddress
#include <sstream>

// Chassis ID subtypes.
#define LLDP_CHASSIS_SUBTYPE_MAC 4
// Port ID subtypes.
#define LLDP_PORT_SUBTYPE_MAC 3
// Management address subtypes.
#define LLDP_MGMT_ADDR_SUBTYPE_IPV4 1

std::string LLDPIdToString(uint8_t subtype, const std::vector<uint8_t> &id)
{
    if(id.empty())
    {
        return "";
    }

    if(((subtype == LLDP_CHASSIS_SUBTYPE_MAC) ||
        (subtype == LLDP_PORT_SUBTYPE_MAC)) &&
        (id.size() == ETH_ADDR_LEN_B))
    {
        MACAddress mac;
        mac.FromByteArray(&id[0]);
        return mac.ToString();
    }

    bool printable = true;
    for(size_t i = 0; i < id.size(); i++)
    {
        if((id[i] < 32) || (id[i] > 126))
        {
            printable = false;
            break;
        }
    }

    if(printable)
    {
        return std::string(id.begin(), id.end());
    }

    std::stringstream ss;
    for(size_t i = 0; i < id.size(); i++)
    {
        char buf[4];
        snprintf(buf, sizeof(buf), "%02x", id[i]);
        ss << buf;
    }
    return ss.str();
}

Status_t LLDPParser::Parse(const uint8_t *const pLLDPPayload,
    uint32_t lldpPayloadLen)
{
    Clear();

    if(!NEED(pLLDPPayload, lldpPayloadLen, 0, LLDP_HDR_MIN_LEN_B))
    {
        return STATUS_ERROR;
    }

    uint32_t offset = 0;
    bool sawEnd = false;

    while(NEED(pLLDPPayload, lldpPayloadLen, offset, LLDP_HDR_MIN_LEN_B))
    {
        uint8_t b0 = pLLDPPayload[offset];
        uint8_t b1 = pLLDPPayload[offset + 1];
        uint8_t tlvType = b0 >> 1;
        uint16_t tlvLen = (uint16_t)(((uint16_t)(b0 & 0x01) << 8) | b1);
        offset += LLDP_HDR_MIN_LEN_B;

        if(tlvType == LLDP_TLV_END)
        {
            sawEnd = true;
            break;
        }

        if(!NEED(pLLDPPayload, lldpPayloadLen, offset, tlvLen))
        {
            return STATUS_ERROR;
        }

        const uint8_t *pValue = &pLLDPPayload[offset];

        switch(tlvType)
        {
            case LLDP_TLV_CHASSIS_ID:
            if(tlvLen >= 1)
            {
                chassisIdSubtype = pValue[0];
                chassisId.assign(pValue + 1, pValue + tlvLen);
            }
            break;

            case LLDP_TLV_PORT_ID:
            if(tlvLen >= 1)
            {
                portIdSubtype = pValue[0];
                portId.assign(pValue + 1, pValue + tlvLen);
            }
            break;

            case LLDP_TLV_TTL:
            if(tlvLen == 2)
            {
                ttlS = PACK_U16_ARR(pValue, 0);
            }
            break;

            case LLDP_TLV_PORT_DESCRIPTION:
            portDescription.assign(reinterpret_cast<const char *>(pValue),
                tlvLen);
            break;

            case LLDP_TLV_SYSTEM_NAME:
            systemName.assign(reinterpret_cast<const char *>(pValue), tlvLen);
            break;

            case LLDP_TLV_SYSTEM_DESCRIPTION:
            systemDescription.assign(reinterpret_cast<const char *>(pValue),
                tlvLen);
            break;

            case LLDP_TLV_SYSTEM_CAPABILITIES:
            if(tlvLen == 4)
            {
                systemCapabilities = PACK_U16_ARR(pValue, 0);
                enabledCapabilities = PACK_U16_ARR(pValue, 2);
                hasSystemCapabilities = true;
            }
            break;

            case LLDP_TLV_MANAGEMENT_ADDRESS:
            {
                // addr string length(1), addr subtype(1), addr(N),
                // interface subtype(1), interface number(4).
                if(tlvLen >= 1)
                {
                    uint8_t addrLen = pValue[0];
                    if(((uint32_t)addrLen + 6) <= tlvLen)
                    {
                        mgmtAddressSubtype = pValue[1];
                        if((mgmtAddressSubtype == LLDP_MGMT_ADDR_SUBTYPE_IPV4) &&
                            (addrLen == (IPV4_ADDRESS_LEN_B + 1)))
                        {
                            mgmtIPv4Address.FromByteArray(&pValue[2]);
                        }
                        mgmtInterfaceSubtype = pValue[2 + addrLen];
                        mgmtInterfaceNumber = PACK_U32_ARR(pValue, 3 + addrLen);
                        hasManagementAddress = true;
                    }
                }
            }
            break;

            case LLDP_TLV_ORGANIZATIONALLY_SPECIFIC:
            orgSpecificTlvCount++;
            break;

            default:
            unknownTlvCount++;
            break;
        }

        offset += tlvLen;
    }

    // A well-formed LLDPDU ends with an End-of-LLDPDU TLV.
    if(!sawEnd)
    {
        return STATUS_ERROR;
    }

    isValid = true;
    return STATUS_OK;
}

std::string LLDPParser::ToString(void)
{
    std::stringstream ss;

    ss << "LLDP Message" << std::endl;
    ss << "\tChassis ID: " << LLDPIdToString(chassisIdSubtype, chassisId) <<
        " (subtype " << std::dec << unsigned(chassisIdSubtype) << ")" <<
        std::endl;
    ss << "\tPort ID:    " << LLDPIdToString(portIdSubtype, portId) <<
        " (subtype " << std::dec << unsigned(portIdSubtype) << ")" << std::endl;
    ss << "\tTTL:        " << std::dec << ttlS << " s" << std::endl;

    if(!portDescription.empty())
    {
        ss << "\tPort desc:  " << portDescription << std::endl;
    }
    if(!systemName.empty())
    {
        ss << "\tSystem name: " << systemName << std::endl;
    }
    if(!systemDescription.empty())
    {
        ss << "\tSystem desc: " << systemDescription << std::endl;
    }
    if(hasSystemCapabilities)
    {
        ss << "\tCapabilities: 0x" << std::hex << systemCapabilities <<
            " (enabled 0x" << enabledCapabilities << ")" << std::endl;
    }
    if(hasManagementAddress)
    {
        ss << "\tMgmt address: ";
        if(mgmtAddressSubtype == LLDP_MGMT_ADDR_SUBTYPE_IPV4)
        {
            ss << mgmtIPv4Address.ToString();
        }
        else
        {
            ss << "(subtype " << std::dec << unsigned(mgmtAddressSubtype) << ")";
        }
        ss << std::endl;
    }

    return ss.str();
}