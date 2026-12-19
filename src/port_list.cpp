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
#include <pcap.h>
#include <cstring>
#include <algorithm>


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
    // leaving its last non-zero rate on screen.
    for(auto it = Base::begin(); it != Base::end(); it++)
    {
        (*it)->RxStats.UpdateBandwidth(1000);
        (*it)->TxStats.UpdateBandwidth(1000);
    }
}

Status_t PortList::QueryInterfaces()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    char pcap_errbuf[PCAP_ERRBUF_SIZE];
    pcap_errbuf[0] = '\0';

    pcap_if_t *alldevsp = NULL;       /* list of interfaces */

    // Query first so a failure leaves the previous interface list intact.
    if (pcap_findalldevs (&alldevsp, pcap_errbuf) < 0)
    {
        m_lastQueryError = pcap_errbuf;
        if(m_lastQueryError.empty())
        {
            m_lastQueryError = "pcap_findalldevs failed";
        }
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
    for(const pcap_if_t *pDev = alldevsp; pDev != NULL; pDev= pDev->next)
    {
        struct pcap_addr * pcapaddr = pDev->addresses;

        MACAddress mac;
        IPv4Address ip;

        if(STATUS_OK != GetMacAddress(pDev->name, mac))
        {
            //printf("MAC address for device %s not found\r\n", pEntry->ifName);
            //continue;
        }

        while(pcapaddr != NULL)
        {
            if(pcapaddr->addr->sa_family  == AF_PACKET)
            {
                //TODO? sockaddr *ifsaddr = (sockaddr*) pcapaddr->addr;
            }
            if(pcapaddr->addr->sa_family  == AF_INET)
            {
                sockaddr_in *ipsaddr = reinterpret_cast<sockaddr_in *>(pcapaddr->addr);
                ip.FromUint32(htonl(ipsaddr->sin_addr.s_addr));
                break;
            }
            else if(pcapaddr->addr->sa_family  == AF_INET6)
            {
                //TODO sockaddr_in6 *ip6saddr = (sockaddr_in6 *)pcapaddr->addr;
            }
            pcapaddr = pcapaddr->next;
        }

        PortPCAP *pEntry = NULL;
        auto it = std::find_if(previous.begin(), previous.end(),
            [pDev](const PortPCAP *pOld) { return strcmp(pOld->ifName, pDev->name) == 0; });
        if(it != previous.end())
        {
            pEntry = *it;
            previous.erase(it);
        }

        if(pEntry != NULL)
        {
            pEntry->id = id;
            pEntry->macAddress = mac;
            pEntry->ipAddress = ip;
        }
        else
        {
            pEntry = new PortPCAP(id, pDev->name, mac, ip);
        }

        Base::push_back(pEntry);
        id++;
    }

    for(auto it = previous.begin(); it != previous.end(); it++)
    {
        delete *it;
    }

    pcap_freealldevs(alldevsp);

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