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

#include "config.h"
#include "tinyxml2.h"
#include "pkt_defs.h"
#include "theme.h"
#include "port.h"
#include <stdio.h>
#include <string.h>
#include <string>

using namespace tinyxml2;

namespace
{
    const char * const DEFAULT_THEME_NAME = "dark";

    uint32_t DefaultThemeIndex(Themes &themes)
    {
        uint32_t idx = themes.NameToIndex(DEFAULT_THEME_NAME);
        return (idx < themes.GetCount()) ? idx : 0;
    }

    bool GetUnsignedAttribute(const XMLElement *pElem, const char *pName,
        uint32_t defaultValue, uint32_t minValue, uint32_t maxValue, uint32_t &value)
    {
        value = defaultValue;
        if (pElem == NULL || pElem->Attribute(pName) == NULL)
        {
            return true;
        }

        unsigned int rawValue = 0;
        if (pElem->QueryUnsignedAttribute(pName, &rawValue) != XML_SUCCESS)
        {
            fprintf(stderr, "Config: invalid value for '%s'\n", pName);
            return false;
        }
        value = (uint32_t)rawValue;
        if (value < minValue || value > maxValue)
        {
            fprintf(stderr, "Config: value for '%s' is out of range\n", pName);
            return false;
        }
        return true;
    }

    bool GetBoolAttribute(const XMLElement *pElem, const char *pName,
        bool defaultValue, bool &value)
    {
        value = defaultValue;
        if (pElem == NULL || pElem->Attribute(pName) == NULL)
        {
            return true;
        }

        if (pElem->QueryBoolAttribute(pName, &value) != XML_SUCCESS)
        {
            fprintf(stderr, "Config: invalid value for '%s'\n", pName);
            return false;
        }
        return true;
    }
}

ConfigData::ConfigData()
{
    m_selectedThemeIndex = DefaultThemeIndex(m_themes);
}

Status_t ConfigData::LoadFromXmlFile(const std::string &filePath)
{
    XMLDocument doc;
    if(doc.LoadFile(filePath.c_str()) == 0)
    {
        PacketDefs.clear();
        m_themes = Themes();
        m_selectedThemeIndex = DefaultThemeIndex(m_themes);

        XMLElement * pPktDefs = doc.FirstChildElement("packetDefs");

        if(pPktDefs != NULL)
        {
            for(XMLElement *pChild = pPktDefs->FirstChildElement(); pChild != NULL; pChild = pChild->NextSiblingElement())
            {
                if (strcmp(pChild->Value(), "pktDef") != 0)
                {
                    continue;
                }
                const XMLElement *pPktDef = pChild;
                PktDef pktDef;
                bool valid = true;

                const char *pName = pPktDef->Attribute("name");
                if (pName != NULL)
                {
                    pktDef.name = std::string(pName);
                }

                const char *pDstMac = pPktDef->Attribute("dstMAC");
                if ((pDstMac != NULL) && (pktDef.def.ethHdr.dstMac.FromString(pDstMac) != STATUS_OK))
                {
                    fprintf(stderr, "Config: invalid dstMAC '%s'\n", pDstMac);
                    continue;
                }
                const char *pSrcMac = pPktDef->Attribute("srcMAC");
                if ((pSrcMac != NULL) && (pktDef.def.ethHdr.srcMac.FromString(pSrcMac) != STATUS_OK))
                {
                    fprintf(stderr, "Config: invalid srcMAC '%s'\n", pSrcMac);
                    continue;
                }
                const char *pDstIp = pPktDef->Attribute("dstIP");
                if ((pDstIp != NULL) && (pktDef.def.ipHdr.dstAddress.FromString(pDstIp) != STATUS_OK))
                {
                    fprintf(stderr, "Config: invalid dstIP '%s'\n", pDstIp);
                    continue;
                }
                const char *pSrcIp = pPktDef->Attribute("srcIP");
                if ((pSrcIp != NULL) && (pktDef.def.ipHdr.srcAddress.FromString(pSrcIp) != STATUS_OK))
                {
                    fprintf(stderr, "Config: invalid srcIP '%s'\n", pSrcIp);
                    continue;
                }

                uint32_t ethType = pktDef.def.ethHdr.ethType;
                uint32_t vid = pktDef.def.ethHdr.vid;
                uint32_t pcp = pktDef.def.ethHdr.pcp;
                uint32_t protocol = pktDef.def.ipHdr.protocol;
                uint32_t dstUdpPort = pktDef.def.udpHdr.dstPort;
                uint32_t srcUdpPort = pktDef.def.udpHdr.srcPort;
                uint32_t dscp = pktDef.def.ipHdr.DSCP;
                uint32_t ecn = pktDef.def.ipHdr.ECN;
                uint32_t pktLenB = 0;
                uint32_t payloadLen = 0;
                uint32_t periodUS = pktDef.periodUS;
                uint32_t noThreads = pktDef.noThreads;
                bool isCTagged = pktDef.def.ethHdr.isCTagged;
                bool isRTagged = pktDef.def.ethHdr.isRTagged;
                bool isEthernetLength = pktDef.def.isEthernetLength;
                bool isIPv4RawPayload = pktDef.def.isIPv4RawPayload;

                valid &= GetUnsignedAttribute(pPktDef, "ethType", ethType, 0, 0xFFFF, ethType);
                valid &= GetBoolAttribute(pPktDef, "isVlanTagged", isCTagged, isCTagged);
                valid &= GetUnsignedAttribute(pPktDef, "vid", vid, 0, 4095, vid);
                valid &= GetUnsignedAttribute(pPktDef, "pcp", pcp, 0, 7, pcp);
                valid &= GetBoolAttribute(pPktDef, "isRTagged", isRTagged, isRTagged);
                valid &= GetBoolAttribute(pPktDef, "isEthernetLength", isEthernetLength, isEthernetLength);
                valid &= GetBoolAttribute(pPktDef, "isIPv4RawPayload", isIPv4RawPayload, isIPv4RawPayload);
                valid &= GetUnsignedAttribute(pPktDef, "protocol", protocol, 0, 255, protocol);
                valid &= GetUnsignedAttribute(pPktDef, "dstUdpPort", dstUdpPort, 0, 65535, dstUdpPort);
                valid &= GetUnsignedAttribute(pPktDef, "srcUdpPort", srcUdpPort, 0, 65535, srcUdpPort);
                valid &= GetUnsignedAttribute(pPktDef, "DSCP", dscp, 0, 63, dscp);
                valid &= GetUnsignedAttribute(pPktDef, "ECN", ecn, 0, 3, ecn);
                valid &= GetUnsignedAttribute(pPktDef, "pktLenB", pktLenB, 0, 0xFFFFFFFF, pktLenB);
                valid &= GetUnsignedAttribute(pPktDef, "payloadLenB", payloadLen, 0, 0xFFFFFFFF, payloadLen);
                // periodUS == 0 means transmit as fast as possible (no sleep).
                valid &= GetUnsignedAttribute(pPktDef, "periodUS", periodUS, 0, 0xFFFFFFFF, periodUS);
                valid &= GetUnsignedAttribute(pPktDef, "noThreads", noThreads, 1, MaxTxThreads(), noThreads);

                if(!valid)
                {
                    continue;
                }

                pktDef.def.ethHdr.ethType = (uint16_t)ethType;
                pktDef.def.ethHdr.isCTagged = isCTagged;
                pktDef.def.ethHdr.vid = (uint16_t)vid;
                pktDef.def.ethHdr.pcp = (uint8_t)pcp;
                pktDef.def.ethHdr.isRTagged = isRTagged;
                // Legacy configs may already use a small EtherType as an
                // 802.3 length even without the new explicit attribute.
                isEthernetLength = isEthernetLength ||
                    (ethType <= ETH_MAX_LENGTH_FIELD_B);
                if(isEthernetLength)
                {
                    pktDef.def.SetEthernetLengthMode(true);
                    isIPv4RawPayload = false;
                }
                else
                {
                    pktDef.def.isEthernetLength = false;
                }
                pktDef.def.ipHdr.protocol = (uint8_t)protocol;
                pktDef.def.ipHdr.DSCP = (uint8_t)dscp;
                pktDef.def.ipHdr.ECN = (uint8_t)ecn;
                pktDef.def.udpHdr.dstPort = (uint16_t)dstUdpPort;
                pktDef.def.udpHdr.srcPort = (uint16_t)srcUdpPort;
                if(isIPv4RawPayload && !isEthernetLength)
                {
                    pktDef.def.SetIPv4RawPayloadMode(true);
                }
                else
                {
                    pktDef.def.isIPv4RawPayload = false;
                }
                pktDef.periodUS = periodUS;
                pktDef.noThreads = noThreads;

                uint32_t minPktLen = pktDef.def.GetPktMinLen();
                uint32_t maxPktLen = pktDef.def.GetPktMaxLen();
                uint32_t overheadB = pktDef.def.GetPktOverhead();
                uint32_t minPayloadLen = (minPktLen > overheadB) ? (minPktLen - overheadB) : 0;
                uint32_t maxPayloadLen = (maxPktLen > overheadB) ? (maxPktLen - overheadB) : 0;

                if((pktLenB == 0) && (payloadLen == 0))
                {
                    pktDef.def.pktLenB = minPktLen;
                    pktDef.def.payloadLen = minPayloadLen;
                }
                else if(pktLenB == 0)
                {
                    if(maxPayloadLen == 0)
                    {
                        fprintf(stderr, "Config: packet overhead exceeds maximum packet length\n");
                        continue;
                    }
                    pktDef.def.payloadLen = MIN(MAX(payloadLen, minPayloadLen), maxPayloadLen);
                    pktDef.def.PayloadLenToPktLen();
                }
                else
                {
                    pktLenB = MIN(MAX(pktLenB, minPktLen), maxPktLen);
                    if(pktLenB <= overheadB)
                    {
                        fprintf(stderr, "Config: packet length underflows payload length\n");
                        continue;
                    }
                    pktDef.def.pktLenB = pktLenB;
                    pktDef.def.PktLenToPayloadLen();
                }

                if(isEthernetLength)
                {
                    pktDef.def.SyncEthernetLength();
                }

                PacketDefs.push_back(pktDef);
            }
        }

        XMLElement * pThemes = doc.FirstChildElement("themes");

        if(pThemes != NULL)
        {
            for(XMLElement *pChild = pThemes->FirstChildElement(); pChild != NULL; pChild = pChild->NextSiblingElement())
            {
                if (strcmp(pChild->Value(), "theme") != 0)
                {
                    continue;
                }
                const XMLElement *pTheme = pChild;
                Theme theme = {};
                const char *pThemeName = pTheme->Attribute("name");
                if (pThemeName != NULL)
                {
                    theme.name = std::string(pThemeName);
                }

                bool valid = true;
                for(uint32_t i = 0; i < THEME_COLOR_COUNT; i++)
                {
                    ThemeColor c =(ThemeColor)i;
                    const char * colorString = ThemeColorEnumToString(c);
                    uint32_t color = theme.colors[i];
                    valid &= GetUnsignedAttribute(pTheme, colorString, color, 0, 15, color);
                    theme.colors[i] = (uint8_t)color;
                }

                if(valid)
                {
                    m_themes.AddOrReplace(theme);
                }
            }
        }

        const XMLElement * pAppearance = doc.FirstChildElement("appearance");
        if(pAppearance != NULL)
        {
            const char *pSelectedTheme = pAppearance->Attribute("selectedTheme");
            if (pSelectedTheme != NULL)
            {
                uint32_t idx = m_themes.NameToIndex(std::string(pSelectedTheme));
                if ((idx < m_themes.GetCount()) && (m_themes.GetByIndex(idx).name == pSelectedTheme))
                {
                    m_selectedThemeIndex = idx;
                }
                else
                {
                    fprintf(stderr, "Config: unknown theme '%s'\n", pSelectedTheme);
                }
            }
        }

        return STATUS_OK;
    }
    else
    {
        return STATUS_ERROR;
    }
}

Status_t ConfigData::SaveToXmlFile(const std::string &filePath)
{
    XMLDocument doc;

    XMLElement *pPktDefs = doc.NewElement("packetDefs");
    doc.InsertEndChild(pPktDefs);

    for(auto it = PacketDefs.begin(); it != PacketDefs.end(); it++)
    {
        XMLElement *pPktDef = pPktDefs->InsertNewChildElement("pktDef");
        pPktDef->SetAttribute("name", it->name.c_str());
        pPktDef->SetAttribute("dstMAC", it->def.ethHdr.dstMac.ToString().c_str());
        pPktDef->SetAttribute("srcMAC", it->def.ethHdr.srcMac.ToString().c_str());
        pPktDef->SetAttribute("ethType", it->def.ethHdr.ethType);
        pPktDef->SetAttribute("isVlanTagged", it->def.ethHdr.isCTagged);
        pPktDef->SetAttribute("vid", it->def.ethHdr.vid);
        pPktDef->SetAttribute("pcp", it->def.ethHdr.pcp);
        pPktDef->SetAttribute("isRTagged", it->def.ethHdr.isRTagged);
        pPktDef->SetAttribute("isEthernetLength", it->def.isEthernetLength);
        pPktDef->SetAttribute("isIPv4RawPayload", it->def.isIPv4RawPayload);

        pPktDef->SetAttribute("dstIP", it->def.ipHdr.dstAddress.ToString().c_str());
        pPktDef->SetAttribute("srcIP", it->def.ipHdr.srcAddress.ToString().c_str());
        pPktDef->SetAttribute("protocol", it->def.ipHdr.protocol);
        pPktDef->SetAttribute("DSCP", it->def.ipHdr.DSCP);
        pPktDef->SetAttribute("ECN", it->def.ipHdr.ECN);

        pPktDef->SetAttribute("dstUdpPort", it->def.udpHdr.dstPort);
        pPktDef->SetAttribute("srcUdpPort", it->def.udpHdr.srcPort);

        pPktDef->SetAttribute("pktLenB", it->def.pktLenB);
        pPktDef->SetAttribute("payloadLenB", it->def.payloadLen);
        pPktDef->SetAttribute("periodUS", it->periodUS);

        pPktDef->SetAttribute("noThreads", it->noThreads);
    }


    XMLElement *pThemes = doc.NewElement("themes");
    doc.InsertEndChild(pThemes);

    for(uint32_t t = 0; t < m_themes.GetCount(); t++)
    {
        XMLElement *pTheme = pThemes->InsertNewChildElement("theme");
        pTheme->SetAttribute("name", m_themes.GetByIndex(t).name.c_str());

        for(uint32_t i = 0; i < THEME_COLOR_COUNT; i++)
        {
            ThemeColor c =(ThemeColor)i;
            const char * colorString = ThemeColorEnumToString(c);
            pTheme->SetAttribute(colorString, m_themes.GetByIndex(t).colors[i]);
        }
    }

    XMLElement * pAppearance = doc.NewElement("appearance");
    doc.InsertEndChild(pAppearance);
    pAppearance->SetAttribute("selectedTheme", GetSelectedThemeName().c_str());


    if(doc.SaveFile(filePath.c_str()) == 0)
    {
        return STATUS_OK;
    }
    else
    {
        return STATUS_ERROR;
    }
}