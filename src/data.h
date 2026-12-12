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

#ifndef DATA_H
#define DATA_H

#include "common.h"
#include "mac_address.h"
#include "ipv4_address.h"
#include "port_list.h"
#include "streamlist.h"
#include "loglist.h"
#include "pktstats.h"
#include "arpdata.h"
#include "igmpdata.h"
#include "config.h"

#include <atomic>
#include <string>

class Data
{
    std::atomic<bool> m_isRunning;
    std::atomic<bool> m_isPaused;
    std::atomic<uint64_t> m_totalPausedUS;
    std::atomic<uint64_t> m_pauseStartUS;
    std::atomic<bool> m_showWireStats;
    std::atomic<bool> m_showPortNames;
    std::atomic<bool> m_enableMouse;

    std::string m_configFilePath;
    
    public:

    Data();
    explicit Data(const std::string& configFilePath);
    ~Data();

    const std::string & GetConfigFilePath() const { return m_configFilePath; }

    Status_t LoadInterfaces();

    void SetPortNames(bool enabled) { m_showPortNames = enabled; }
    bool IsPortNamesEnabled(void) { return m_showPortNames.load(); }

    void SetWireStats();
    void SetDataStats();
    bool IsWireStats();
    bool IsRunning(void);
    bool IsMouseEnabled(void);
    void SetMouseEnabled(void);
    void SetMouseDisabled(void);

    bool IsPaused();
    void Pause();
    uint64_t GetActiveTimeMS(void);

    bool IsMACMe(MACAddress mac);
    bool IsIPv4Me(IPv4Address ipv4);

    void StopThreads(void);

    PortList Ports;
    StreamList Streams;
    LogList Log;
    PktStats Stats;
    PktStats TxStats;
    
    ARPData ARP;
    IGMPData IGMP;
    ConfigData Config;

    Status_t LoadConfig(void);
    Status_t SaveConfig(void);

    void UpdateStats();
};


#endif