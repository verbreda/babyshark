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

#ifndef IGMP_DATA_H
#define IGMP_DATA_H

#include "mac_address.h"
#include "ipv4_address.h"
#include <vector>
#include <mutex>
#include "igmp_parser.h"
#include "constants.h"

#define IGMP_MAX_ENTRIES 100

struct IGMPEntry
{
    IPv4Address srcIP;
    IPv4Address dstIP;
    IPv4Address groupIP;

    IGMPType type;

    uint32_t count;
    uint64_t lastTimeUS;

    IGMPEntry()
    {
        srcIP.Zero();
        dstIP.Zero();
        groupIP.Zero();
        type = IGMP_TYPE_V1_QUERY;
        count = 0;
        lastTimeUS = getTimeUS();
    }

    bool IsEqual(const IGMPEntry &pOther) const
    {
        if((srcIP == pOther.srcIP) &&
        (dstIP == pOther.dstIP) &&
        (groupIP == pOther.groupIP) &&
        type == pOther.type)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
};


class IGMPData : public std::vector<IGMPEntry>
{
    std::mutex m_mutex;
    uint32_t m_selectedIdx;

    void pruneOld(uint64_t nowUS);

    public:
    IGMPData();

    uint32_t SelectedIdx() { return m_selectedIdx; }

    void Lock();
    void Unlock();
    void AddMessage(IPv4Address srcIP, IPv4Address dstIP, const IGMPParser& igmpData);

    void PageUp()
    {
        m_selectedIdx =
            (m_selectedIdx >= PAGE_SCROLL_DEFAULT_COUNT) ?
            m_selectedIdx - PAGE_SCROLL_DEFAULT_COUNT :
            0;
    }
    void PageDown()
    {
        if(empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx =
            (m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT < size()) ?
            m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT :
            size()-1;
    }
    void LineUp()
    {
        m_selectedIdx =
            (m_selectedIdx > 0) ?
            m_selectedIdx - 1 :
            0;
    }
    void LineDown()
    {
        if(empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx =
            (m_selectedIdx + 1 < size()) ?
            m_selectedIdx + 1 :
            size() - 1;
    }
};


#endif
