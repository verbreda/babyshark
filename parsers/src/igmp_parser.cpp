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

#include "igmp_parser.h"
#include "ipv4_address.h"
#include "parser.h"
#include "checksum16.h"
#include <sstream>

struct IGMPGroupIPToStrEntry
{
    IPv4Address ip;
    std::string str;
};

static const IGMPGroupIPToStrEntry g_igmpGroupIPToStr[] =
{
    { IPv4Address(224,0,0,1), "AllHosts" },
    { IPv4Address(224,0,0,2), "AllRouters" },
    { IPv4Address(224,0,0,13), "PIM" },
    { IPv4Address(224,0,0,22), "IGMPv3" },
    { IPv4Address(224,0,0,107), "PTPv2 pdly" },
    { IPv4Address(224,0,0,251), "mDNS" },
    { IPv4Address(224,0,0,252), "LLMNR" },
    { IPv4Address(224,0,1,1), "NTP" },
    { IPv4Address(224,0,1,129), "PTP except pdly" },
    { IPv4Address(239,255,255,250), "SSDP" }
};

static const uint32_t g_igmpGroupCount = sizeof(g_igmpGroupIPToStr) / sizeof(IGMPGroupIPToStrEntry);

Status_t IGMPParser::Parse(
    const uint8_t *const pIGMPPayload, uint32_t igmpPayloadLen)
{
    Clear();

    if(!NEED(pIGMPPayload, igmpPayloadLen, 0, IGMP_V1_V2_LEN))
    {
        return STATUS_ERROR;
    }

    type = (IGMPType)(pIGMPPayload[0]);

    //Checksum offload can leave a zero checksum; otherwise validate it.
    uint16_t checksum = PACK_U16_ARR(pIGMPPayload, 2);
    if((checksum != 0) &&
        (checksum16(0, pIGMPPayload, igmpPayloadLen) != 0))
    {
        return STATUS_ERROR;
    }

    if((type == IGMP_TYPE_V1_QUERY) || (type == IGMP_TYPE_V1_REPORT))
    {
        //Same for query or report
        groupAddress.FromByteArray(&pIGMPPayload[4]);
        isValid = true;
        return STATUS_OK;
    }
    else if((type == IGMP_TYPE_V2_REPORT) ||
        (type == IGMP_TYPE_V2_V1_REPORT) ||
        (type == IGMP_TYPE_V2_LEAVE_GROUP))
    {
        //Same for query or report
        maxRespTimeMS = (uint32_t)pIGMPPayload[1] * 100;
        groupAddress.FromByteArray(&pIGMPPayload[4]);
        isValid = true;
        return STATUS_OK;
    }
    else if((type == IGMP_TYPE_V2_V3_QUERY) && (igmpPayloadLen >= 8))
    {
        uint8_t maxRespCode = pIGMPPayload[1];
        if(maxRespCode < 128)
        {
            maxRespTimeMS = maxRespCode * 100;
        }
        else
        {
            uint32_t mant = (uint32_t)maxRespCode & 0x0F;
            uint32_t exp = (uint32_t)((maxRespCode >> 4) & 0x07);
            maxRespTimeMS = ((mant | 0x10) << (exp + 3)) * 100;
        }

        groupAddress.FromByteArray(&pIGMPPayload[4]);

        if(igmpPayloadLen > 12) //source specific query
        {
            sFlag = (((pIGMPPayload[8] >> 3) & 0x1) == 0x1);

            querierRobustness = pIGMPPayload[8] & 0x07;
            uint8_t qqic = pIGMPPayload[9];
            if(qqic < 128)
            {
                queryIntervalCS = qqic * 100;
            }
            else
            {
                uint32_t mant = (uint32_t)qqic & 0x0F;
                uint32_t exp = (uint32_t)((qqic >> 4) & 0x07);
                queryIntervalCS = ((mant | 0x10) << (exp + 3)) * 100;
            }

            uint32_t numSources = PACK_U16(pIGMPPayload[10], pIGMPPayload[11]);

            uint32_t offset = 12;

            if(igmpPayloadLen < offset + 4*numSources)
            {
                return STATUS_ERROR;
            }

            for(uint32_t i = 0; i < numSources; i++)
            {
                IPv4Address srcAddr;
                srcAddr.FromByteArray(&pIGMPPayload[offset]);
                offset += 4;

                querySources.push_back(srcAddr);
            }
        }

        isValid = true;

        return STATUS_OK;
    }
    else if((type == IGMP_TYPE_V3_REPORT) && (igmpPayloadLen >= 8))
    {
        uint16_t numGroups = PACK_U16(pIGMPPayload[6], pIGMPPayload[7]);

        uint32_t offset = 8;
        for(uint16_t i = 0; i < numGroups; i++)
        {
            if(offset + 8 > igmpPayloadLen)
            {
                return STATUS_ERROR;
            }
            IGMPV3GroupRecord rec;
            rec.recordType = (IGMPV3RecordType) pIGMPPayload[offset++];
            uint8_t auxDataLen = pIGMPPayload[offset++];

            //The fixed record body (numSources + multicast address) must be
            //present before any of it is read.
            if(((uint64_t)offset + 6) > igmpPayloadLen)
            {
                return STATUS_ERROR;
            }

            uint16_t numSources = PACK_U16(pIGMPPayload[offset], pIGMPPayload[offset+1]);
            offset += 2;

            rec.mcastAddr.FromByteArray(&pIGMPPayload[offset]);
            offset += 4;

            if(((uint64_t)offset + (uint64_t)numSources * 4) >
                igmpPayloadLen)
            {
                return STATUS_ERROR;
            }
            

            for(uint16_t s = 0; s < numSources; s++)
            {
                IPv4Address srcAddr;
                srcAddr.FromByteArray(&pIGMPPayload[offset]);

                rec.sources.push_back(srcAddr);
                offset += 4;
            }

            //Aux Data Len is in 32-bit words, not bytes.
            uint32_t auxDataBytes = (uint32_t)auxDataLen * 4;
            if(((uint64_t)offset + auxDataBytes) > igmpPayloadLen)
            {
                return STATUS_ERROR;
            }
            offset += auxDataBytes;

            v3Report.groupRecords.push_back(rec);
        }

        isValid = true;

        return STATUS_OK;                
    }
    else
    {
        return STATUS_ERROR;
    }
   
}

std::string IGMPGroupIPToStr(IPv4Address groupIP)
{
    for(uint32_t i = 0; i < g_igmpGroupCount; i++)
    {
        if(groupIP == g_igmpGroupIPToStr[i].ip)
        {
            return g_igmpGroupIPToStr[i].str;
        }
    }

    return "";
}

std::string IGMPParser::ToString()
{
    std::stringstream ss;

    ss << "IGMP Message" << std::endl;

    ss << "\tType: 0x" << std::hex << unsigned(type) <<
     "(" << IGMPTypeToStr(type) << ")" << std::endl;

    switch(type)
    {
    case IGMP_TYPE_V1_QUERY:
    case IGMP_TYPE_V1_REPORT:
    ss << "\tGroup Address: " << groupAddress.ToString() << std::endl;
    break;

    case IGMP_TYPE_V2_V1_REPORT:
    case IGMP_TYPE_V2_REPORT:
    case IGMP_TYPE_V2_LEAVE_GROUP:
    case IGMP_TYPE_V2_V3_QUERY:
    ss << "\tGroup Address: " << groupAddress.ToString() << std::endl;
    ss << "\tMax Resp Time: " << std::dec << maxRespTimeMS << " ms" << std::endl;
    for(uint32_t i =0; i<querySources.size(); i++)
    {
        ss << "\tSource " << std::dec << i << ": " << querySources[i].ToString() << std::endl;
    }
    break;

    

    case IGMP_TYPE_V3_REPORT:
    for(uint32_t i =0; i<v3Report.groupRecords.size(); i++)
    {
        ss << "\tGroup: " << v3Report.groupRecords[i].mcastAddr.ToString() << std::endl;
        for(uint32_t j =0; j<v3Report.groupRecords[i].sources.size(); j++)
        {
            ss << "\tSource " << std::dec << i << ": " << v3Report.groupRecords[i].sources[j].ToString() << std::endl;
        }
    }
    break;
    default:
    break;
    };


    return ss.str();
}


std::string IGMPTypeToStr(IGMPType type)
{
    std::string str = "";

    switch(type)
    {
    case IGMP_TYPE_V1_QUERY:
    str = "V1 query";
    break;
    case IGMP_TYPE_V1_REPORT:
    str = "V1 report";
    break;
    case IGMP_TYPE_V2_V3_QUERY:
    str = "V2 or V3 query";
    break;
    case IGMP_TYPE_V2_V1_REPORT:
    str = "V2 as V1 report";
    break;
    case IGMP_TYPE_V2_REPORT:
    str = "V2 report";
    break;
    case IGMP_TYPE_V2_LEAVE_GROUP:
    str = "V2 leave group";
    break;
    case IGMP_TYPE_V3_REPORT:
    str = "V3 report";
    break;
    default:
    str = "unknown";
    break;
    };

    return str;
}