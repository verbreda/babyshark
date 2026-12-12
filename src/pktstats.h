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

#ifndef PKT_STATS_H
#define PKT_STATS_H

#include "common.h"
#include <mutex>
#include <cstddef>

#define STATS_FINE_BIN_MS 1u
#define STATS_FINE_BIN_CNT 1024u // ~1.024 s at 1 ms resolution
#define STATS_COARSE_BIN_MS 10u
#define STATS_COARSE_BIN_CNT 1024u // ~10.24 s at 10 ms resolution
#define STATS_FINE_WINDOW_MS \
    ((uint64_t)STATS_FINE_BIN_MS * STATS_FINE_BIN_CNT)
// Ethernet preamble (8), FCS (4) and inter-frame gap (12). VLAN/R-tag bytes
// are already part of the captured frame length.
#define STATS_WIRE_OVERHEAD_B (8u + 4u + 12u)

inline uint32_t StatsWireLenFromFrameB(uint32_t frameLenB)
{
    return frameLenB + STATS_WIRE_OVERHEAD_B;
}

class PktStats
{
    mutable std::mutex m_mutex;

    uint64_t m_fineSumsWireB[STATS_FINE_BIN_CNT];
    uint64_t m_coarseSumsWireB[STATS_COARSE_BIN_CNT];
    uint64_t m_lastFineBinNumber;
    uint64_t m_lastCoarseBinNumber;
    uint32_t m_lastFineBinIdx;
    uint32_t m_lastCoarseBinIdx;
    uint64_t m_lastUpdateTimeMS;
    uint64_t m_lastRxTimeUS;
    uint64_t m_ageUS;
    uint64_t m_totalDataBytes;
    uint64_t m_totalWireBytes;
    uint64_t m_totalPkts;
    uint64_t m_bpsWireLast;
    uint64_t m_bpsWirePeak;
    uint64_t m_oversizePkts;
    uint64_t m_unsupportedPkts;

    void updateTime(uint64_t currentTimeUS);

    struct WireRing
    {
        const uint64_t *pSums;
        uint32_t binMS;
        uint32_t binCnt;
        uint32_t lastIdx;
    };

    WireRing SelectWireRing(uint64_t windowMS) const;

    public:

    PktStats();
    PktStats(const PktStats& other);

    void AddToStats(uint32_t pktLenB);
    void AddOversizePkt();
    void AddUnsupportedPkt();
    void ClearStats();
    void UpdateBandwidth(uint32_t windowMS);

    uint64_t GetLastUpdateTimeMS(void) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_lastUpdateTimeMS;
    }

    uint64_t TotalDataBytes() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_totalDataBytes;
    }

    void GetWireMbps(double *pArrMbps, uint32_t cnt, uint64_t windowMS) const;

    uint64_t TotalWireBytes() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_totalWireBytes;
    }

    uint64_t TotalPkts() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_totalPkts;
    }

    uint64_t OversizePkts() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_oversizePkts;
    }

    uint64_t UnsupportedPkts() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_unsupportedPkts;
    }

    uint64_t AgeMS() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_ageUS/1000;
    }

    uint64_t PeakWireBandwidth(void) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_bpsWirePeak;
    }

    uint64_t WireBandwidth(void) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_bpsWireLast;
    }
};


void Base10ToSIStr(uint64_t cnt, char *siStr, size_t size);

#endif
