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

    memcpy(m_sumsDataB, other.m_sumsDataB, sizeof(m_sumsDataB));
    memcpy(m_sumsWireB, other.m_sumsWireB, sizeof(m_sumsWireB));
    m_lastBinIdx = other.m_lastBinIdx;
    m_lastUpdateTimeMS = other.m_lastUpdateTimeMS;
    m_lastRxTimeUS = other.m_lastRxTimeUS;
    m_ageUS = other.m_ageUS;
    m_totalDataBytes = other.m_totalDataBytes;
    m_totalWireBytes = other.m_totalWireBytes;
    m_totalPkts = other.m_totalPkts;
    m_bpsDataLast = other.m_bpsDataLast;
    m_bpsDataPeak = other.m_bpsDataPeak;
    m_bpsWireLast = other.m_bpsWireLast;
    m_bpsWirePeak = other.m_bpsWirePeak;
}

void PktStats::ClearStats()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    memset(m_sumsDataB, 0, BIN_CNT*sizeof(uint64_t));
    memset(m_sumsWireB, 0, BIN_CNT*sizeof(uint64_t));
    m_lastBinIdx = 0;
    m_totalDataBytes = 0;
    m_totalWireBytes = 0;
    m_totalPkts = 0;
    m_ageUS = 0;
    m_bpsDataLast = 0;
    m_bpsDataPeak = 0;
    m_bpsWireLast = 0;
    m_bpsWirePeak = 0;

    uint64_t nowUS = getTimeUS();
    m_lastRxTimeUS = nowUS;
    m_lastUpdateTimeMS = nowUS/1000;
}

void PktStats::updateTime(uint64_t currentTimeUS)
{
    uint64_t nowMS = currentTimeUS/1000;

    if(nowMS > m_lastUpdateTimeMS)
    {
        uint64_t elapsedMS = nowMS - m_lastUpdateTimeMS;
        uint64_t binsToClear = (elapsedMS > BIN_CNT) ? BIN_CNT : elapsedMS;

        for(uint64_t i = 0; i < binsToClear; i++)
        {
            m_lastBinIdx = (m_lastBinIdx + 1) % BIN_CNT;
            m_sumsDataB[m_lastBinIdx] = 0;
            m_sumsWireB[m_lastBinIdx] = 0;
        }

        m_lastUpdateTimeMS = nowMS;
    }

    m_ageUS = (currentTimeUS > m_lastRxTimeUS) ?
        currentTimeUS - m_lastRxTimeUS : 0;
}

void PktStats::AddToStats(uint32_t pktLenB)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    uint64_t nowUS = getTimeUS();
    updateTime(nowUS);

    m_sumsDataB[m_lastBinIdx] += pktLenB;
    m_totalDataBytes += pktLenB;

    pktLenB += (8 + 4 + 12);
    m_sumsWireB[m_lastBinIdx] += pktLenB;
    m_totalWireBytes += pktLenB;
    m_totalPkts++;
    m_lastRxTimeUS = nowUS;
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

    // A window may not divide evenly into the requested number of points.
    // Hand each point its fractional share of the most recent bins.
    uint64_t binsToScan = (windowMS < BIN_CNT) ? windowMS : BIN_CNT;
    double binsPerCnt = (double)windowMS / (double)cnt;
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
                uint32_t binIdx = (m_lastBinIdx + BIN_CNT - binOffset) % BIN_CNT;
                bytesPerCnt += (double)m_sumsWireB[binIdx] * overlap;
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

    //Get one bin before the current one
    uint32_t binIdx = (m_lastBinIdx == 0) ?  BIN_CNT-1 : m_lastBinIdx -1;
    uint64_t sumData = 0;
    uint64_t sumWire = 0;
    uint32_t binsToScan = (windowMS < BIN_CNT) ? windowMS : BIN_CNT;

    //Add the sums working from most recent to oldest
    for (uint32_t i = 0; i < binsToScan; i++)
    {
        sumData += m_sumsDataB[binIdx];
        sumWire += m_sumsWireB[binIdx];

        if(binIdx == 0)
        {
            binIdx = BIN_CNT-1;
        }
        else
        {
            binIdx--;
        }
    }

    m_bpsDataLast = 1000ull * sumData * 8ull / (uint64_t)windowMS;

    if(m_bpsDataLast > m_bpsDataPeak)
    {
        m_bpsDataPeak = m_bpsDataLast;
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

    if(cnt >= 1000000000ull)
    {
        snprintf(siStr, size, "%3.2f G", (double)cnt/1000000000.0);
    }
    else if(cnt >= 1000000ull)
    {
        snprintf(siStr, size, "%3.2f M", (double)cnt/1000000.0);
    }
    /*else if(cnt >= 1000ull)
    {
        snprintf(siStr, size, "%3.2f k", (double)cnt/1000.0);
    }*/
    else
    {
        snprintf(siStr, size, "%" PRIu64, cnt);
    }
}
