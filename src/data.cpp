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

#include "data.h"

#include "common.h"
#include "streamlist.h"
#include "loglist.h"
#include "arpdata.h"
#include "icmpdata.h"
#include "pkt_parser.h"
#include "port_list.h"
#include "pkt_defs.h"
#include "config.h"
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <pwd.h>
#include <unistd.h>


static void captureCallback(PortPCAP *pPort, void * pRef, const uint8_t *pPacket, uint32_t packetLen, struct timeval ts);

static void transmitCallback(PortPCAP *pPort, void * pRef, const uint8_t *pPacket, uint32_t packetLen);


// static inline bool file_exists(const std::string& name)
// {
//     std::ifstream f(name.c_str());
//     return f.good();
// }


Data::Data() : Data(std::string())
{
}

Data::Data(const std::string& configFilePath) :
    m_isRunning(true),
    m_isPaused(false),
    m_totalPausedUS(0),
    m_pauseStartUS(0),
    m_showWireStats(false),
    m_showPortNames(true),
    m_enableMouse(true)
{
    LoadInterfaces();

    if(!configFilePath.empty())
    {
        m_configFilePath = configFilePath;
    }
    else
    {
        const char *homeDir = getenv("HOME");
        std::string baseDir;

        if((homeDir != NULL) && (homeDir[0] != '\0'))
        {
            baseDir = homeDir;
        }
        else
        {
            const struct passwd *pUserInfo = getpwuid(getuid());
            if((pUserInfo != NULL) && (pUserInfo->pw_dir != NULL) &&
                (pUserInfo->pw_dir[0] != '\0'))
            {
                baseDir = pUserInfo->pw_dir;
            }
            else
            {
                baseDir = ".";
            }
        }

        m_configFilePath = baseDir + "/babyshark.xml";
    }

    LoadConfig();
}

Data::~Data()
{
}

Status_t Data::LoadInterfaces()
{
    Status_t status = Ports.QueryInterfaces();
    Ports.SetRxCallback(captureCallback, this);
    Ports.SetTxCallback(transmitCallback, this);
    return status;
}

void Data::SetWireStats()
{
    m_showWireStats = true;
}

void Data::SetDataStats()
{
    m_showWireStats = false;
}

bool Data::IsWireStats()
{
    return m_showWireStats;
}

bool Data::IsMouseEnabled(void)
{
    return m_enableMouse;
}

void Data::SetMouseEnabled(void)
{
    m_enableMouse = true;
}
void Data::SetMouseDisabled(void)
{
    m_enableMouse = false;
}

void transmitCallback(PortPCAP *pPort, void * pRef, const uint8_t *pPacket, uint32_t packetLen)
{
    pPort->TxStats.AddToStats(packetLen);
}

void captureCallback(PortPCAP *pPort, void * pRef, const uint8_t *pPacket, uint32_t packetLen, struct timeval ts)
{
    Data *pData = static_cast<Data *>(pRef);

    if((pPacket != NULL) && (packetLen > 0 ) && (!pData->IsPaused()))
    {
        PktParser parser;
        parser.portId = pPort->id;
        Status_t status = parser.Parse(pPacket, packetLen);
        bool isFragment = parser.IsFragment();

        // Frames that are neither fully parsed nor a recognised IP fragment
        // are unsupported. They are still omitted from the byte/packet
        // totals, but the interface page reports them separately.
        if((status != STATUS_OK) && !isFragment)
        {
            pPort->RxStats.AddUnsupportedPkt();
        }

        //Fragments are logged as individual frames even when a transport
        //header is incomplete. Only fully parsed, non-fragment packets are
        //eligible for stream matching and higher-level protocol tracking.
        if((status == STATUS_OK) || isFragment)
        {
            pData->Log.AddEntry(parser, ts);
            pPort->RxStats.AddToStats(packetLen);

            if((status == STATUS_OK) && !isFragment)
            {
                pData->Streams.AddOrUpdate(parser);
                if(parser.arpHdr.isValid)
                {
                    pData->ARP.AddMessage(parser.arpHdr);
                }
                else if(parser.igmpHdr.isValid)
                {
                    pData->IGMP.AddMessage(
                        parser.ipHdr.srcAddress,
                        parser.ipHdr.dstAddress,
                        parser.igmpHdr);
                }
                else if(parser.icmpHdr.isValid)
                {
                    pData->ICMP.AddMessage(
                        parser.ipHdr.srcAddress,
                        parser.ipHdr.dstAddress,
                        parser.icmpHdr);
                }
            }
        }
    }
}


bool Data::IsMACMe(MACAddress mac)
{
    return Ports.IsMACMe(mac);
}

bool Data::IsIPv4Me(IPv4Address ipv4)
{
    return Ports.IsIPv4Me(ipv4);
}

bool Data::IsRunning(void)
{
    return m_isRunning;
}

void Data::StopThreads(void)
{
    Ports.CloseAll();
    m_isRunning = false;
}


void Data::UpdateStats()
{
    if(!m_isPaused)
    {
        Streams.UpdateStats();
        // Keep port bandwidth current even when no page is drawing the
        // Stats table, and freeze it while capture is paused.
        Ports.UpdateStats();
    }
}

bool Data::IsPaused()
{
    return m_isPaused;
}

void Data::Pause()
{
    uint64_t nowUS = getTimeUS();

    if(m_isPaused.load())
    {
        uint64_t pauseStartUS = m_pauseStartUS.load();

        if(nowUS > pauseStartUS)
        {
            m_totalPausedUS.fetch_add(nowUS - pauseStartUS);
        }

        m_pauseStartUS = 0;
        m_isPaused = false;
    }
    else
    {
        m_pauseStartUS = nowUS;
        m_isPaused = true;
    }
}

uint64_t Data::GetActiveTimeMS(void)
{
    uint64_t nowUS = getTimeUS();
    uint64_t pausedUS = m_totalPausedUS.load();

    if(m_isPaused.load())
    {
        uint64_t pauseStartUS = m_pauseStartUS.load();

        if(nowUS > pauseStartUS)
        {
            pausedUS += nowUS - pauseStartUS;
        }
    }

    return (nowUS > pausedUS) ? (nowUS - pausedUS)/1000 : 0;
}

Status_t Data::LoadConfig(void)
{
    return Config.LoadFromXmlFile(m_configFilePath);
}

Status_t Data::SaveConfig(void)
{
    return Config.SaveToXmlFile(m_configFilePath);
}