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

#ifndef IGMP_PARSER_H
#define IGMP_PARSER_H


#include "common.h"
#include <cstring>

#include "ipv4_address.h"
#include "mac_address.h"
#include <vector>

#define IGMP_V1_V2_LEN 8
#define IGMP_ALL_HOSTS_IPV4 "224.0.0.1"
#define IGMP_TTL 1

#define IGMP_V3_MIN_LEN 12

#define IGMP_V3_MAX_SOURCES 366

enum IGMPType : uint8_t
{
    IGMP_TYPE_V1_QUERY = 1,
    IGMP_TYPE_V1_REPORT = 2,
    IGMP_TYPE_V2_V3_QUERY = 0x11,
    IGMP_TYPE_V2_V1_REPORT = 0x12,
    IGMP_TYPE_V2_REPORT = 0x16,
    IGMP_TYPE_V2_LEAVE_GROUP = 0x17,
    IGMP_TYPE_V3_REPORT = 0x22
};

enum IGMPV3RecordType
{
    MODE_IS_INCLUDE = 1,
    MODE_IS_EXCLUDE = 2,
    MODE_CHANGE_TO_INCLUDE = 3,
    MODE_CHANGE_TO_EXCLUDE = 4,
    MODE_ALLOW_NEW_SOURCES = 5,
    MODE_BLOCK_OLD_SOURCES = 6
};

struct IGMPV3GroupRecord
{
    IGMPV3RecordType recordType;


    IPv4Address mcastAddr;
    std::vector<IPv4Address> sources;

    IGMPV3GroupRecord()
    {
        Clear();
    }
    
    void Clear(void)
    {
        recordType = MODE_IS_INCLUDE;
        mcastAddr.Zero();
        sources.clear();
    }
};


struct IGMPV3Report
{
    std::vector<IGMPV3GroupRecord> groupRecords;

    IGMPV3Report()
    {
        Clear();
    }
    
    void Clear(void)
    {
        for(auto it = groupRecords.begin(); it != groupRecords.end(); ++it)
        {
            it->Clear();
        }
        groupRecords.clear();
    }
};

struct IGMPParser
{
    IGMPType type;

    uint32_t maxRespTimeMS;
   
    IPv4Address groupAddress; //zero for genery queries

    //V3 queries only
    bool sFlag;
    uint8_t querierRobustness;
    uint32_t queryIntervalS; //in seconds, with legacy x100 scaling

    std::vector<IPv4Address> querySources;

    IGMPV3Report v3Report;
    
    bool isValid;

    IGMPParser()
    {
        Clear();
    }

    void Clear(void)
    {
        type = (IGMPType)0;
        maxRespTimeMS = 0;
        sFlag = false;
        querierRobustness = 0;
        queryIntervalS = 0;
        groupAddress.Zero();
        querySources.clear();
        v3Report.Clear();

        isValid =false;
    }


    bool IsEqual(const IGMPParser &pOther)
    {
        if((isValid != pOther.isValid) || (type != pOther.type))
        {
            return false;
        }
        if(!isValid)
        {
            return true;
        }
        if((groupAddress != pOther.groupAddress) ||
            (maxRespTimeMS != pOther.maxRespTimeMS))
        {
            return false;
        }

        if(type == IGMP_TYPE_V3_REPORT)
        {
            if(v3Report.groupRecords.size() !=
                pOther.v3Report.groupRecords.size())
            {
                return false;
            }

            for(size_t i = 0; i < v3Report.groupRecords.size(); i++)
            {
                const IGMPV3GroupRecord &rec = v3Report.groupRecords[i];
                const IGMPV3GroupRecord &otherRec =
                    pOther.v3Report.groupRecords[i];

                if((rec.recordType != otherRec.recordType) ||
                    (rec.mcastAddr != otherRec.mcastAddr) ||
                    (rec.sources.size() != otherRec.sources.size()))
                {
                    return false;
                }
                for(size_t j = 0; j < rec.sources.size(); j++)
                {
                    if(rec.sources[j] != otherRec.sources[j])
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        if((sFlag != pOther.sFlag) ||
            (querierRobustness != pOther.querierRobustness) ||
            (queryIntervalS != pOther.queryIntervalS) ||
            (querySources.size() != pOther.querySources.size()))
        {
            return false;
        }
        for(size_t i = 0; i < querySources.size(); i++)
        {
            if(querySources[i] != pOther.querySources[i])
            {
                return false;
            }
        }

        return true;
    }

   

    Status_t Parse(
        const uint8_t *const pIGMPPayload, uint32_t igmpPayloadLen);

    std::string ToString();
};


std::string IGMPGroupIPToStr(IPv4Address groupIP);

std::string IGMPTypeToStr(IGMPType type);


#endif