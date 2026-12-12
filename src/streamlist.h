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

#ifndef STREAM_LIST_H
#define STREAM_LIST_H

#include <list>
#include <mutex>
#include "streamitem.h"
#include "pkt_parser.h"
#include "constants.h"

class StreamList
{
    StreamItem * m_list[STREAM_MAX_COUNT];
    // UI pages lock the list externally and then call accessors, so the
    // internal locks must be recursive.
    std::recursive_mutex m_mutex;
    uint32_t m_selectedIdx;

public:
    StreamList();
    ~StreamList();
    void LockList(){m_mutex.lock();}
    void UnlockList(){m_mutex.unlock();}

    uint32_t SelectedIdx()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return m_selectedIdx;
    }

    void SetSelectedIdx(uint32_t selectedIdx)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        if(selectedIdx < STREAM_MAX_COUNT)
        {
            m_selectedIdx = selectedIdx;
        }
    }

    void Home()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx = 0;
    }

    void End()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx = STREAM_MAX_COUNT-1;
    }

    void PageUp()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx =
            (m_selectedIdx >= PAGE_SCROLL_DEFAULT_COUNT) ?
            m_selectedIdx - PAGE_SCROLL_DEFAULT_COUNT :
            0;
    }
    void PageDown()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx =
            (m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT < STREAM_MAX_COUNT) ?
            m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT :
            STREAM_MAX_COUNT-1;
    }
    void LineUp()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx =
            (m_selectedIdx > 0) ?
            m_selectedIdx - 1 :
            0;
    }
    void LineDown()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx =
            (m_selectedIdx + 1 < STREAM_MAX_COUNT) ?
            m_selectedIdx + 1 :
            STREAM_MAX_COUNT - 1;
    }

    void ClearStats();
    void UpdateStats();

    void Clear();

    void AddOrUpdate(const PktParser &pktParser, uint32_t wireLenB);
    void RemoveOld(uint64_t ageMS);

private:
    void updateEntry(struct StreamItem *pItem, const PktParser &pktParser,
        uint32_t wireLenB);
    void addEntry(const PktParser &pktParser, uint32_t wireLenB);

public:

    struct StreamItem * GetItem(uint32_t idx);
    struct StreamItem * GetSelectedItem(void);

    void Sort(StreamSort sortType);
};

#endif
