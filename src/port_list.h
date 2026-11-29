/*
The MIT License (MIT)

Copyright (c) 2019 David Verbree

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

#ifndef PORT_LIST_H
#define PORT_LIST_H

#include "common.h"
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include "port.h"
#include <vector>
#include <mutex>

class PortList : public std::vector<PortPCAP*>
{
    std::mutex m_mutex;
    uint32_t m_selectedIdx;

    public:
    
    explicit PortList();
    virtual ~PortList();

    void QueryInterfaces();

    void SetRxCallback(fPCAPRecvCallback rxCallback, void * pRef);
    void SetTxCallback(fPCAPTransmitCallback txCallback, void * pRef);

    void CloseAll();

    uint32_t SelectedIdx() { return m_selectedIdx; }
    void SetSelectedIdx(uint32_t selectedIdx) 
    { 
        if(selectedIdx < size())
        {
            m_selectedIdx = selectedIdx; 
        }
    }

    void LockPortList(){m_mutex.lock();}
    void UnlockPortList(){m_mutex.unlock();}

    void Home()
    {
        m_selectedIdx = 0;
    }

    void End()
    {
        m_selectedIdx = empty() ? 0 : size()-1;
    }

    void LineUp() 
    { 
        m_selectedIdx = 
            (m_selectedIdx > 0) ?
            m_selectedIdx - 1 :
            0;
    }
    void LineDown() 
    {
        if(empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx = 
            (m_selectedIdx + 1 < size()) ?
            m_selectedIdx + 1 :
            size() - 1;
    }

    bool IsMACMe(MACAddress mac)
    {
        for(auto it = begin(); it != end(); it++)
        {
            if((*it)->macAddress == mac)
            {
                return true;
            }
        }
        return false;
    }
    bool IsIPv4Me(IPv4Address ip)
    {
        for(auto it = begin(); it != end(); it++)
        {
            if((*it)->ipAddress == ip)
            {
                return true;
            }
        }
        return false;
    }

    uint32_t CapturingCount()
    {
        uint32_t cnt = 0;
        for(auto it = begin(); it != end(); it++)
        {
            if((*it)->isActive)
            {
                cnt++;
            }
        }
        return cnt;
    }
    uint32_t TransmittingCount()
    {
        uint32_t cnt = 0;
        for(auto it = begin(); it != end(); it++)
        {
            if((*it)->isTxActive)
            {
                cnt++;
            }
        }
        return cnt;
    }
};


#endif
