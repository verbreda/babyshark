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

#ifndef PKT_DEFS_H
#define PKT_DEFS_H

#include "common.h"
#include <thread>
#include <vector>
#include <string>
#include "pkt_parser.h"
#include "tinyxml2.h"
#include "constants.h"

// Transmit thread counts are bounded by the CPU capacity of the machine this
// binary is running on (hardware_concurrency() can return 0 on some systems).
inline uint32_t MaxTxThreads()
{
    static const uint32_t cores = []() -> uint32_t
    {
        uint32_t n = std::thread::hardware_concurrency();
        return (n == 0) ? 1u : n;
    }();
    return cores;
}


struct PktDef
{
    std::string name;
    uint32_t periodUS;
    uint32_t noThreads;
    PktParser def;

    PktDef() : name("undefined"), periodUS(1000000), noThreads(1)
    {
        def.Clear();
        def.ethHdr.dstMac.FromString(DEFAULT_DST_MAC);
        def.ethHdr.srcMac.FromString(DEFAULT_SRC_MAC);
        def.ethHdr.ethType = ETH_TYPE_IPV4;
        def.ethHdr.vid = 1;
        def.ethHdr.pcp = 7;
        def.ethHdr.isCTagged = true;
        def.ethHdr.isValid = true;
        def.ipHdr.srcAddress.FromString("192.168.1.1");
        def.ipHdr.dstAddress.FromString("239.0.0.1");
        def.ipHdr.isValid = true;
        def.udpHdr.srcPort = 1234;
        def.udpHdr.dstPort = 1234;
        def.udpHdr.isValid = true;
        def.pktLenB = 128;
        def.PktLenToPayloadLen();
    }
};

class PktDefs : public std::vector<PktDef>
{
    uint32_t m_selectedIdx;

    public:
    PktDefs();
    ~PktDefs();
    uint32_t SelectedIdx()
    {
        ClampSelection();
        return m_selectedIdx;
    }

    void ClampSelection()
    {
        if (empty())
        {
            m_selectedIdx = 0;
        }
        else if (m_selectedIdx >= size())
        {
            m_selectedIdx = (uint32_t)size() - 1;
        }
    }

    void ValidateSelection()
    {
        ClampSelection();
    }

    void Home()
    {
        m_selectedIdx = 0;
    }

    void End()
    {
        if (empty())
        {
            m_selectedIdx = 0;
        }
        else
        {
            m_selectedIdx = (uint32_t)size() - 1;
        }
    }

    void SetSelectedIdx(uint32_t selectedIdx)
    {
        if (selectedIdx < size())
        {
            m_selectedIdx = selectedIdx;
        }
        else
        {
            ClampSelection();
        }
    }

    void LineUp()
    {
        if (empty())
        {
            m_selectedIdx = 0;
            return;
        }
        ClampSelection();
        m_selectedIdx =
            (m_selectedIdx > 0) ?
            m_selectedIdx - 1 :
            0;
    }
    void LineDown()
    {
        if (empty())
        {
            m_selectedIdx = 0;
            return;
        }
        ClampSelection();
        m_selectedIdx =
            (m_selectedIdx + 1 < size()) ?
            m_selectedIdx + 1 :
            (uint32_t)size() - 1;
    }
};

#endif