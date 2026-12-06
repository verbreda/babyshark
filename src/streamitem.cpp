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

#include "streamitem.h"
#include <cstdlib>
#include <cstring>
#include <mutex>


StreamItem::StreamItem(const StreamItem& other)
    : PktStats(other),
      m_isInUse(other.m_isInUse.load()),
      m_isLocked(other.m_isLocked.load())
{
    std::lock_guard<std::mutex> lock(other.m_mutex);
    m_parsedPkt = other.m_parsedPkt;
}

void StreamItem::Clear()
{
    if(!m_isLocked.load())
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_parsedPkt.Clear();
        }
        m_isInUse = false;
    }
}

void StreamItem::SetParsedPkt(const PktParser & parsedPkt)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_parsedPkt = parsedPkt;
}

bool StreamItem::IsEqualTo(const PktParser& other)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_parsedPkt.IsEqual(other);
}

int StreamItem::Compare(StreamSort sortType, StreamItem &other)
{
    int retval = 0;
    uint16_t thisport = 0xffff;
    uint16_t otherport = 0xffff;

    //A self-comparison would make std::lock() try to lock the same mutex
    //twice (undefined behaviour); report equality instead.
    if(this == &other)
    {
        return 0;
    }

    // Both parsed packets are read while sorting; protect them together so
    // capture thread updates cannot race with the comparator.
    std::unique_lock<std::mutex> lockThis(m_mutex, std::defer_lock);
    std::unique_lock<std::mutex> lockOther(other.m_mutex, std::defer_lock);
    std::lock(lockThis, lockOther);

    switch(sortType)
    {
        case SORT_BANDWIDTH:
        if(WireBandwidth() > other.WireBandwidth())
        {
            retval = -1;
        }
        else if(WireBandwidth() < other.WireBandwidth())
        {
            retval = 1;
        }
        break;

        case SORT_DST_IP:
        if((m_parsedPkt.ipHdr.isValid) && 
            (!other.m_parsedPkt.ipHdr.isValid))
        {
            retval = -1;
        }
        else if((!m_parsedPkt.ipHdr.isValid) && 
            (other.m_parsedPkt.ipHdr.isValid))
        {
            retval = 1;
        }
        else if((m_parsedPkt.ipHdr.isValid) && 
            (other.m_parsedPkt.ipHdr.isValid) && 
            (m_parsedPkt.ipHdr.dstAddress < other.m_parsedPkt.ipHdr.dstAddress))
        {
            retval = -1;
        }
        else if((m_parsedPkt.ipHdr.isValid) && 
            (other.m_parsedPkt.ipHdr.isValid) && 
            (m_parsedPkt.ipHdr.dstAddress > other.m_parsedPkt.ipHdr.dstAddress))
        {
            retval = 1;
        }
        break;

        case SORT_DST_MAC:
        if(m_parsedPkt.ethHdr.dstMac < other.m_parsedPkt.ethHdr.dstMac)
        {
            retval = -1;
        }
        else if(m_parsedPkt.ethHdr.dstMac > other.m_parsedPkt.ethHdr.dstMac)
        {
            retval = 1;
        }
        break;

        case SORT_DST_PORT:
        
        if(m_parsedPkt.udpHdr.isValid)
        {
            thisport = m_parsedPkt.udpHdr.dstPort;
        }
        else if(m_parsedPkt.tcpHdr.isValid)
        {
            thisport = m_parsedPkt.tcpHdr.dstPort;
        }
        
        if(other.m_parsedPkt.udpHdr.isValid)
        {
            otherport = other.m_parsedPkt.udpHdr.dstPort;
        }
        else if(other.m_parsedPkt.tcpHdr.isValid)
        {
            otherport = other.m_parsedPkt.tcpHdr.dstPort;
        }

        if((thisport != 0xffff) && (otherport == 0xffff))
        {
            retval = -1;
        }
        else if((thisport == 0xffff) && (otherport != 0xffff))
        {
            retval = 1;
        }
        else if((thisport != 0xffff) && (otherport != 0xffff))
        {
            if(thisport < otherport)
            {
                retval = -1;
            }
            else if(thisport > otherport)
            {
                retval = 1;
            }
        }

        break;

        default:
        break;
    };

    return retval;
}