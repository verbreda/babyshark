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
#include "constants.h"
#include <vector>
#include <mutex>
#include <string>

class PortList : public std::vector<PortPCAP*>
{
    // Recursive so a page can hold LockPortList() across a table draw while
    // the table's size()/at()/operator[] calls take the same lock. Every
    // accessor below is serialized against QueryInterfaces() and selection
    // changes.
    mutable std::recursive_mutex m_mutex;
    uint32_t m_selectedIdx;
    std::string m_lastQueryError;

    typedef std::vector<PortPCAP*> Base;

    public:
    
    explicit PortList();
    virtual ~PortList();

    // Locked vector accessors. Hiding the base versions keeps direct reads
    // synchronized without changing existing call sites.
    size_t size() const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return Base::size();
    }
    bool empty() const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return Base::empty();
    }
    PortPCAP* at(size_t idx)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return Base::at(idx);
    }
    PortPCAP* at(size_t idx) const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return Base::at(idx);
    }
    PortPCAP* operator[](size_t idx)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return Base::operator[](idx);
    }
    PortPCAP* operator[](size_t idx) const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return Base::operator[](idx);
    }

    Status_t QueryInterfaces();
    std::string LastQueryError() const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return m_lastQueryError;
    }

    void SetRxCallback(fPCAPRecvCallback rxCallback, void * pRef);
    void SetTxCallback(fPCAPTransmitCallback txCallback, void * pRef);

    void CloseAll();

    uint32_t SelectedIdx() const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return m_selectedIdx;
    }
    void SetSelectedIdx(uint32_t selectedIdx) 
    { 
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        if(selectedIdx < Base::size())
        {
            m_selectedIdx = selectedIdx; 
        }
    }

    void LockPortList(){m_mutex.lock();}
    void UnlockPortList(){m_mutex.unlock();}


    void UpdateStats(void);

    void Home()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx = 0;
    }

    void End()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        m_selectedIdx = Base::empty() ? 0 : (uint32_t)(Base::size() - 1);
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
        if(Base::empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx =
            (m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT < (uint32_t)Base::size()) ?
            m_selectedIdx + PAGE_SCROLL_DEFAULT_COUNT :
            (uint32_t)(Base::size() - 1);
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
        if(Base::empty())
        {
            m_selectedIdx = 0;
            return;
        }
        m_selectedIdx = 
            (m_selectedIdx + 1 < (uint32_t)Base::size()) ?
            m_selectedIdx + 1 :
            (uint32_t)(Base::size() - 1);
    }

    bool IsMACMe(MACAddress mac)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        for(auto it = Base::begin(); it != Base::end(); it++)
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
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        for(auto it = Base::begin(); it != Base::end(); it++)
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
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        uint32_t cnt = 0;
        for(auto it = Base::begin(); it != Base::end(); it++)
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
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        uint32_t cnt = 0;
        for(auto it = Base::begin(); it != Base::end(); it++)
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
