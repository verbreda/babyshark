/*
The MIT License (MIT)

Copyright (c) 2026 David Verbree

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

#include "icmpdata.h"
#include "ipv4_address.h"
#include <algorithm>
#include <vector>
#include <mutex>
#include "icmp_parser.h"


ICMPData::ICMPData()
{
    m_selectedIdx = 0;
}

void ICMPData::Lock()
{
    m_mutex.lock();
}

void ICMPData::Unlock()
{
    m_mutex.unlock();
}

static uint64_t icmpLastActivityUS(const ICMPEntry& entry)
{
    return std::max(entry.lastRequestTimeUS, entry.lastResponseTimeUS);
}

static bool icmpIdMatches(const ICMPEntry& entry, const ICMPParser& icmpData)
{
    return (!icmpData.hasIdSeq) || (entry.id == icmpData.id);
}

void ICMPData::pruneOld(uint64_t nowUS)
{
    uint64_t expireUS = (uint64_t)ENTRY_EXPIRE_MS * 1000ull;

    for(auto it = begin(); it != end();)
    {
        uint64_t lastUS = icmpLastActivityUS(*it);
        if((lastUS != 0) && (nowUS > lastUS) && ((nowUS - lastUS) > expireUS))
        {
            it = erase(it);
        }
        else
        {
            ++it;
        }
    }

    while(size() > ICMP_MAX_ENTRIES)
    {
        auto oldest = std::min_element(begin(), end(),
            [](const ICMPEntry& a, const ICMPEntry& b)
            {
                return icmpLastActivityUS(a) < icmpLastActivityUS(b);
            });
        erase(oldest);
    }

    if(m_selectedIdx >= size())
    {
        m_selectedIdx = empty() ? 0 : (uint32_t)(size()-1);
    }
}

void ICMPData::AddMessage(
    IPv4Address srcIP, IPv4Address dstIP, const ICMPParser& icmpData)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    uint64_t nowUS = getTimeUS();
    pruneOld(nowUS);

    if(icmpData.type == ICMP_TYPE_ECHO_REQUEST)
    {
        for(auto it = begin(); it != end(); it++)
        {
            if((it->requesterIP == srcIP) &&
                (it->requestedIP == dstIP) &&
                icmpIdMatches(*it, icmpData))
            {
                it->lastRequestTimeUS = nowUS;
                it->lastSeq = icmpData.seq;
                it->requestCount++;
                return;
            }
        }

        //Not found -- add new entry
        ICMPEntry entry;

        entry.requesterIP = srcIP;
        entry.requestedIP = dstIP;
        entry.responseValid = false;
        entry.id = icmpData.id;
        entry.lastSeq = icmpData.seq;
        entry.requestCount = 1;
        entry.lastRequestTimeUS = nowUS;
        entry.lastResponseTimeUS = 0;
        push_back(entry);
    }
    else if(icmpData.type == ICMP_TYPE_ECHO_REPLY)
    {
        for(auto it = begin(); it != end(); it++)
        {
            if((it->requestedIP == srcIP) &&
                (it->requesterIP == dstIP) &&
                icmpIdMatches(*it, icmpData))
            {
                it->responderIP = srcIP;
                it->lastResponseTimeUS = nowUS;

                if(!it->responseValid)
                {
                    it->responseCount = 1;
                    it->responseValid = true;
                }
                else
                {
                    it->responseCount++;
                }
                return;
            }
        }

        //Not found -- add new entry
        ICMPEntry entry;

        entry.requestedIP = srcIP;
        entry.requesterIP = dstIP;
        entry.responderIP = srcIP;

        entry.responseValid = true;
        entry.id = icmpData.id;
        entry.lastSeq = icmpData.seq;
        entry.requestCount = 0;
        entry.responseCount = 1;
        entry.lastRequestTimeUS = 0;
        entry.lastResponseTimeUS = nowUS;
        push_back(entry);
    }

    pruneOld(nowUS);
}
