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

#ifndef STREAM_ITEM_H
#define STREAM_ITEM_H

#include "common.h"
#include "pkt_parser.h"
#include <atomic>
#include <mutex>
#include "pktstats.h"

enum StreamSort
{
    SORT_BANDWIDTH,
    SORT_DST_PORT,
    SORT_DST_IP,
    SORT_DST_MAC
};


class StreamItem : public PktStats
{
    PktParser m_parsedPkt;
    std::atomic<bool> m_isInUse;
    std::atomic<bool> m_isLocked;
    mutable std::mutex m_mutex;
    
    public:

    StreamItem() : m_isInUse(false), m_isLocked(false)
    {
        Clear();
    }
    ~StreamItem()
    {

    }

    void Clear();

    bool IsInUse()
    {
        return m_isInUse.load();
    }
    bool IsLocked()
    {
        return m_isLocked.load();
    }
    void SetInUse(bool inUse)
    {
        if(!m_isLocked.load())
        {
            m_isInUse = inUse;
        }
    }
    void SetLocked(bool locked)
    {
        // Always allow unlocking, even if the entry is no longer in use.
        if(locked && !m_isInUse.load())
        {
            return;
        }
        m_isLocked = locked;
    }

    void SetParsedPkt(const PktParser & parsedPkt);

    PktParser ParsedPkt()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_parsedPkt;
    }

    bool IsEqualTo(const PktParser& other);

    int Compare(StreamSort sortType, StreamItem &other);

    // Explicitly copy the inherited PktStats state. PktStats owns a mutex,
    // so the compiler-generated copy would default-construct it instead.
    StreamItem(const StreamItem& other);
};



#endif