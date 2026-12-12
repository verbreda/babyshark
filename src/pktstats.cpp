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
#include "pktstats.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

PktStats::PktStats()
{
    ClearStats();
}

PktStats::PktStats(const PktStats& other)
{
    std::lock_guard<std::mutex> lock(other.m_mutex);

    memcpy(m_fineSumsWireB, other.m_fineSumsWireB,
        sizeof(m_fineSumsWireB));
    memcpy(m_coarseSumsWireB, other.m_coarseSumsWireB,
        sizeof(m_coarseSumsWireB));
    m_lastFineBinNumber = other.m_lastFineBinNumber;
    m_lastCoarseBinNumber = other.m_lastCoarseBinNumber;
    m_lastFineBinIdx = other.m_lastFineBinIdx;
    m_lastCoarseBinIdx = other.m_lastCoarseBinIdx;
    m_lastUpdateTimeMS = other.m_lastUpdateTimeMS;
    m_lastRxTimeUS = other.m_lastRxTimeUS;
    m_ageUS = other.m_ageUS;
    m_totalDataBytes = other.m_totalDataBytes;
    m_totalWireBytes = other.m_totalWireBytes;
    m_totalPkts = other.m_totalPkts;
    m_bpsWireLast = other.m_bpsWireLast;
    m_bpsWirePeak = other.m_bpsWirePeak;
    m_oversizePkts = other.m_oversizePkts;
    m_unsupportedPkts = other.m_unsupportedPkts;
}

void PktStats::ClearStats()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    memset(m_fineSumsWireB, 0, sizeof(m_fineSumsWireB));
    memset(m_coarseSumsWireB, 0, sizeof(m_coarseSumsWireB));
    m_totalDataBytes = 0;
    m_totalWireBytes = 0;
    m_totalPkts = 0;
    m_oversizePkts = 0;
    m_unsupportedPkts = 0;
    m_ageUS = 0;
    m_bpsWireLast = 0;
    m_bpsWirePeak = 0;

    uint64_t nowUS = getTimeUS();
    uint64_t nowMS = nowUS/1000;
    m_lastRxTimeUS = nowUS;
    m_lastUpdateTimeMS = nowMS;
    m_lastFineBinNumber = nowMS / STATS_FINE_BIN_MS;
    m_lastCoarseBinNumber = nowMS / STATS_COARSE_BIN_MS;
    m_lastFineBinIdx = m_lastFineBinNumber % STATS_FINE_BIN_CNT;
    m_lastCoarseBinIdx = m_lastCoarseBinNumber % STATS_COARSE_BIN_CNT;
}

static void ClearAdvancedBins(uint64_t *pSums, uint32_t binCnt,
    uint32_t &lastIdx, uint64_t binsAdvanced, uint32_t newIdx)
{
    if(binsAdvanced >= binCnt)
    {
        memset(pSums, 0, binCnt*sizeof(uint64_t));
        lastIdx = newIdx;
        return;
    }

    for(uint64_t i = 0; i < binsAdvanced; i++)
    {
        lastIdx = (lastIdx + 1) % binCnt;
        pSums[lastIdx] = 0;
    }
}

void PktStats::updateTime(uint64_t currentTimeUS)
{
    uint64_t nowMS = currentTimeUS/1000;

    if(nowMS > m_lastUpdateTimeMS)
    {
        uint64_t fineBinNumber = nowMS / STATS_FINE_BIN_MS;
        uint64_t coarseBinNumber = nowMS / STATS_COARSE_BIN_MS;

        ClearAdvancedBins(m_fineSumsWireB, STATS_FINE_BIN_CNT,
            m_lastFineBinIdx, fineBinNumber - m_lastFineBinNumber,
            fineBinNumber % STATS_FINE_BIN_CNT);
        m_lastFineBinNumber = fineBinNumber;

        ClearAdvancedBins(m_coarseSumsWireB, STATS_COARSE_BIN_CNT,
            m_lastCoarseBinIdx, coarseBinNumber - m_lastCoarseBinNumber,
            coarseBinNumber % STATS_COARSE_BIN_CNT);
        m_lastCoarseBinNumber = coarseBinNumber;

        m_lastUpdateTimeMS = nowMS;
    }

    m_ageUS = (currentTimeUS > m_lastRxTimeUS) ?
        currentTimeUS - m_lastRxTimeUS : 0;
}

void PktStats::AddToStats(uint32_t pktLenB)
{
    uint32_t wireLenB = StatsWireLenFromFrameB(pktLenB);
    std::lock_guard<std::mutex> lock(m_mutex);

    uint64_t nowUS = getTimeUS();
    updateTime(nowUS);

    m_totalDataBytes += pktLenB;

    m_fineSumsWireB[m_lastFineBinIdx] += wireLenB;
    m_coarseSumsWireB[m_lastCoarseBinIdx] += wireLenB;
    m_totalWireBytes += wireLenB;
    m_totalPkts++;
    m_lastRxTimeUS = nowUS;
}

void PktStats::AddOversizePkt()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_oversizePkts++;
}

void PktStats::AddUnsupportedPkt()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_unsupportedPkts++;
}

PktStats::WireRing PktStats::SelectWireRing(uint64_t windowMS) const
{
    WireRing ring;

    // The fine ring preserves 1 ms resolution for short zoom windows.
    // Longer windows use the coarse ring so the full history fits.
    if(windowMS <= STATS_FINE_WINDOW_MS)
    {
        ring.pSums = m_fineSumsWireB;
        ring.binMS = STATS_FINE_BIN_MS;
        ring.binCnt = STATS_FINE_BIN_CNT;
        ring.lastIdx = m_lastFineBinIdx;
    }
    else
    {
        ring.pSums = m_coarseSumsWireB;
        ring.binMS = STATS_COARSE_BIN_MS;
        ring.binCnt = STATS_COARSE_BIN_CNT;
        ring.lastIdx = m_lastCoarseBinIdx;
    }

    return ring;
}

void PktStats::GetWireMbps(double *pArrMbps, uint32_t cnt, uint64_t windowMS) const
{
    if((pArrMbps == NULL) || (cnt == 0) || (windowMS == 0))
    {
        return;
    }

    for(uint32_t i = 0; i < cnt; i++)
    {
        pArrMbps[i] = 0.0;
    }

    std::lock_guard<std::mutex> lock(m_mutex);

    WireRing ring = SelectWireRing(windowMS);

    // Convert the window from milliseconds to ring bins. Each bin holds
    // binMS milliseconds, so a point that partially covers a bin weights
    // that bin's byte count by the overlap.
    uint64_t binsToScan = (windowMS + ring.binMS - 1) / ring.binMS;

    if(binsToScan > ring.binCnt)
    {
        binsToScan = ring.binCnt;
    }

    double binsPerCnt = ((double)windowMS / (double)ring.binMS) / (double)cnt;
    double pointsPerS = 1000.0 * (double)cnt / (double)windowMS;

    for(uint32_t i = 0; i < cnt; i++)
    {
        double start = (double)i * binsPerCnt;
        double end = (double)(i+1) * binsPerCnt;
        uint32_t firstBin = (uint32_t)start;
        uint32_t lastBin = (end >= (double)binsToScan) ?
            (uint32_t)(binsToScan-1) : (uint32_t)end;
        double bytesPerCnt = 0.0;

        for(uint32_t binOffset = firstBin;
            (binOffset <= lastBin) && (binOffset < binsToScan);
            binOffset++)
        {
            double overlap = std::min((double)(binOffset+1), end) -
                std::max((double)binOffset, start);

            if(overlap > 0.0)
            {
                uint32_t binIdx =
                    (ring.lastIdx + ring.binCnt - binOffset) % ring.binCnt;
                bytesPerCnt += (double)ring.pSums[binIdx] * overlap;
            }
        }

        pArrMbps[cnt-1-i] = bytesPerCnt * 8.0 * pointsPerS / 1000000.0;
    }
}

void PktStats::UpdateBandwidth(uint32_t windowMS)
{
    if(windowMS == 0)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    uint64_t nowUS = getTimeUS();
    updateTime(nowUS);

    WireRing ring = SelectWireRing(windowMS);

    //Get one bin before the current one
    uint32_t binIdx = (ring.lastIdx == 0) ?
        ring.binCnt-1 : ring.lastIdx -1;
    uint64_t sumWire = 0;
    uint64_t binsToScan = (windowMS + ring.binMS - 1) / ring.binMS;

    if(binsToScan > ring.binCnt)
    {
        binsToScan = ring.binCnt;
    }

    //Add the sums working from most recent to oldest
    for (uint64_t i = 0; i < binsToScan; i++)
    {
        sumWire += ring.pSums[binIdx];

        if(binIdx == 0)
        {
            binIdx = ring.binCnt-1;
        }
        else
        {
            binIdx--;
        }
    }

    m_bpsWireLast = 1000ull * sumWire * 8ull / (uint64_t)windowMS;

    if(m_bpsWireLast > m_bpsWirePeak)
    {
        m_bpsWirePeak = m_bpsWireLast;
    }
}


void Base10ToSIStr(uint64_t cnt, char *siStr, size_t size)
{
    if((siStr == NULL) || (size == 0))
    {
        return;
    }

    if(cnt >= 1000000000000ull)
    {
        snprintf(siStr, size, "%3.2f T", (double)cnt/1000000000000.0);
    }
    else if(cnt >= 1000000000ull)
    {
        snprintf(siStr, size, "%3.2f G", (double)cnt/1000000000.0);
    }
    else if(cnt >= 1000000ull)
    {
        snprintf(siStr, size, "%3.2f M", (double)cnt/1000000.0);
    }
    else if(cnt >= 1000ull)
    {
        snprintf(siStr, size, "%3.2f k", (double)cnt/1000.0);
    }
    else
    {
        snprintf(siStr, size, "%" PRIu64, cnt);
    }
}
