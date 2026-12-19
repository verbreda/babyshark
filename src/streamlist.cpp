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

#include "common.h"
#include "streamlist.h"
#include <algorithm>
#include <list>
#include <mutex>
#include <numeric>
#include "streamitem.h"
#include <cstring>

StreamList::StreamList()
{
    m_selectedIdx = 0;
    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        m_list[i] = new StreamItem();
    }
}

StreamList::~StreamList()
{
    LockList();
    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        delete m_list[i];
    }
    UnlockList();
}

void StreamList::Clear()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        m_list[i]->SetLocked(false);
        m_list[i]->Clear();
    }
}

void StreamList::updateEntry(struct StreamItem *pItem, const PktParser &pktParser)
{
    pItem->SetParsedPkt(pktParser);
    pItem->AddToStats(pktParser.pktLenB);
}

void StreamList::addEntry(const PktParser &pktParser)
{
    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        if(!m_list[i]->IsInUse())
        {
            m_list[i]->SetLocked(false);
            m_list[i]->Clear();
            m_list[i]->ClearStats();
            m_list[i]->SetInUse(true);

            updateEntry(m_list[i], pktParser);
            return;
        }
    }
}


void StreamList::AddOrUpdate(const PktParser &pktParser)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        if(m_list[i]->IsInUse() && m_list[i]->IsEqualTo(pktParser))
        {
            updateEntry(m_list[i], pktParser);
            return;
        }
    }

    addEntry(pktParser);
}


void StreamList::RemoveOld(uint64_t ageMS)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        if(m_list[i]->IsInUse() && (m_list[i]->AgeMS() >= ageMS))
        {
            // An old entry may have been locked by the UI. Release it so the
            // slot can be reused by a new stream.
            m_list[i]->SetLocked(false);
            m_list[i]->SetInUse(false);
        }
    }
}

struct StreamItem * StreamList::GetItem(uint32_t idx)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    if(idx >= STREAM_MAX_COUNT)
    {
        return NULL;
    }

    return m_list[idx];
}

struct StreamItem * StreamList::GetSelectedItem(void)
{
    return GetItem(SelectedIdx());
}

void StreamList::Sort(StreamSort sortType)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    // Remember which stream is selected so sorting does not change the
    // selection to a different stream.
    const StreamItem *pSelected = GetItem(m_selectedIdx);

    uint32_t order[STREAM_MAX_COUNT];
    std::iota(order, order + STREAM_MAX_COUNT, 0);

    std::sort(order, order + STREAM_MAX_COUNT,
        [this, sortType](uint32_t a, uint32_t b) -> bool
        {
            StreamItem *pA = m_list[a];
            StreamItem *pB = m_list[b];
            bool inUseA = pA->IsInUse();
            bool inUseB = pB->IsInUse();

            if(inUseA != inUseB)
            {
                return inUseA;
            }

            // inUseA == inUseB here: the mismatch case returned above.
            if(inUseA)
            {
                int cmp = pA->Compare(sortType, *pB);
                if(cmp != 0)
                {
                    return cmp < 0;
                }
            }

            // Deterministic tie-break gives a strict weak ordering.
            return a < b;
        });

    StreamItem *newList[STREAM_MAX_COUNT];
    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        newList[i] = m_list[order[i]];
    }
    memcpy(m_list, newList, sizeof(m_list));

    // Default to the first row. The last slot is usually empty, so it is a
    // poor fallback when no selected stream is found after sorting.
    m_selectedIdx = 0;
    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        if(m_list[i] == pSelected)
        {
            m_selectedIdx = i;
            break;
        }
    }
}

void StreamList::ClearStats()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        m_list[i]->ClearStats();
    }
}

void StreamList::UpdateStats()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    for(uint32_t i = 0; i < STREAM_MAX_COUNT; i++)
    {
        if(m_list[i]->IsInUse())
        {
            m_list[i]->UpdateBandwidth(3000);
        }
    }
}
