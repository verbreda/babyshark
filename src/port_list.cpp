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

#include "port_list.h"
#include "port.h"
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <cstring>
#include <algorithm>

#include "pcap_iface_mgr/interface_manager.hpp"

namespace {

MACAddress FromLibMac(const pcap_iface_mgr::MacAddress& mac)
{
    return MACAddress(mac.bytes);
}

IPv4Address FromLibIp(const pcap_iface_mgr::Ipv4Address& ip)
{
    IPv4Address out(ip.bytes[0], ip.bytes[1], ip.bytes[2], ip.bytes[3]);
    return out;
}

} // namespace


PortList::PortList()
{
    m_selectedIdx = 0;
}

void PortList::CloseAll()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    for(auto it = begin(); it != end(); it++)
    {
        (*it)->PortClose();
    }
}


void PortList::UpdateStats(void)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    // Update every port, open or closed. UpdateBandwidth() advances the
    // time bins, so an idle or closed port decays to zero instead of
    // leaving its last non-zero rate on screen. PortPCAP also copies the
    // library's oversize counter into the app-facing RX stats view.
    for(auto it = Base::begin(); it != Base::end(); it++)
    {
        (*it)->UpdateStats();
    }
}

Status_t PortList::QueryInterfaces()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    // Query first so a failure leaves the previous interface list intact.
    std::string queryError;
    const std::vector<pcap_iface_mgr::InterfaceInfo> interfaces =
        pcap_iface_mgr::discover_interfaces(&queryError);
    if(!queryError.empty())
    {
        m_lastQueryError = queryError;
        return STATUS_ERROR;
    }

    m_lastQueryError.clear();

    // Close every port before rebuilding the list, but keep the existing
    // objects until the new device list is walked so counters and capture
    // filters survive a reload for interfaces that still exist. Unmatched
    // objects are deleted below.
    std::vector<PortPCAP*> previous;
    previous.reserve(Base::size());
    for(auto it = Base::begin(); it != Base::end(); it++)
    {
        (*it)->PortClose();
        previous.push_back(*it);
    }
    Base::clear();

    m_selectedIdx = 0;

    uint32_t id = 0;
    for(const pcap_iface_mgr::InterfaceInfo& info : interfaces)
    {
        const MACAddress mac = FromLibMac(info.mac);
        const IPv4Address ip = FromLibIp(info.ipv4);

        PortPCAP *pEntry = NULL;
        auto it = std::find_if(previous.begin(), previous.end(),
            [&info](const PortPCAP *pOld)
            {
                return strcmp(pOld->ifName, info.name.c_str()) == 0;
            });
        if(it != previous.end())
        {
            pEntry = *it;
            previous.erase(it);
            pEntry->id = id;
            pEntry->UpdateAddresses(mac, ip);
        }
        else
        {
            pEntry = new PortPCAP(id, info.name.c_str(), mac, ip);
        }

        Base::push_back(pEntry);
        id++;
    }

    for(auto it = previous.begin(); it != previous.end(); it++)
    {
        delete *it;
    }

    return STATUS_OK;
}

PortList::~PortList()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    for(auto it = begin(); it != end(); it++)
    {
        (*it)->PortClose();
        delete *it;
    }
    clear();
}

void PortList::SetRxCallback(fPCAPRecvCallback rxCallback, void * pRef)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    for(auto it = begin(); it != end(); it++)
    {
        (*it)->SetRxCallback(rxCallback, pRef);
    }
}

void PortList::SetTxCallback(fPCAPTransmitCallback txCallback, void * pRef)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    for(auto it = begin(); it != end(); it++)
    {
        (*it)->SetTxCallback(txCallback, pRef);
    }
}