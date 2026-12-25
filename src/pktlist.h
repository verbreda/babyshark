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

#ifndef PKT_LIST_H
#define PKT_LIST_H

#include <list>
#include <mutex>
#include "pkt_parser.h"
#include "constants.h"

struct PktEntry
{
    uint32_t pktNo = 0;
    PktParser pkt;
    struct timeval ts = {};
};


class PktList
{
    PktEntry m_list[PKT_LIST_MAX_COUNT];
    // Pages lock the list externally and then call the accessors below.
    std::recursive_mutex m_mutex;
    uint32_t m_nextIdx = 0;
    uint32_t m_count = 0;
    uint32_t m_nextPktNo = 0;



public:
    PktList();
    ~PktList();
    void LockList(){m_mutex.lock();}
    void UnlockList(){m_mutex.unlock();}

    void AddEntry(const PktParser& pktParser, struct timeval ts);
    void Clear();

    uint32_t Count()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return m_count;
    }

public:

    struct PktEntry * GetItemFromTail(uint32_t idx);
    struct PktEntry * GetItemFromHead(uint32_t idx);

};

#endif
