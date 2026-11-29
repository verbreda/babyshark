/*
The MIT License (MIT)

Copyright (c) 2024 David Verbree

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

#include "ptp_parser.h"
#include <gtest/gtest.h>
#include "pkt_parser.h"
#include "checksum16.h"
#include <pcap/pcap.h>
#include <string>
#include <iostream>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>


#define PTP_V1_PCAP_FILE_NAME "PTP_sync.pcap"
#define PTP_V2_PCAP_FILE_NAME "ptpv2.pcap"

#define PTP_V2_DELAY_REQ_PKT_IDX 0
#define PTP_V2_SYNC_PKT_IDX 1
#define PTP_V2_ANNOUNCE_IDX 2

char g_errBuf[PCAP_ERRBUF_SIZE];

char g_pcapPath[FILENAME_MAX];

#define BUFFER_SIZE 65535

PktParser parser;
uint8_t pktBuffer[BUFFER_SIZE];
uint32_t pktLen = 0;

pcap_t * g_pcapHandle = NULL;

static Status_t GetPCAPPacket(const char * filename, uint32_t pktIdx, uint8_t *pBuffer, uint32_t *pLen)
{
    char filepath[FILENAME_MAX];
    snprintf(filepath, sizeof(filepath), "%s/%s", g_pcapPath, filename);

    pcap_t *pcapHandle = pcap_open_offline(filepath, g_errBuf);

    if(pcapHandle == NULL)
    {
        std::cout << "pcap_open_offline failed with" << std::string(g_errBuf) << std::endl;
        return STATUS_ERROR;
    }

    struct pcap_pkthdr *header;
    const u_char *pkt_data;

    for(uint32_t i = 0; i <= pktIdx; i++)
    {
        if(1 != pcap_next_ex(pcapHandle, &header, &pkt_data))
        {
            pcap_close(pcapHandle);
            return STATUS_ERROR;
        }
    }

    //caplen is the number of bytes actually captured, and may be less than len.
    if(header->caplen > BUFFER_SIZE)
    {
        pcap_close(pcapHandle);
        return STATUS_ERROR;
    }

    memcpy(pBuffer, pkt_data, header->caplen);
    *pLen = (uint32_t)header->caplen;

    pcap_close(pcapHandle);
    return STATUS_OK;
}

TEST(TestPTPParsing, TestPTPv1SyncParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V1_PCAP_FILE_NAME, 0, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}

TEST(TestPTPParsing, TestPTPv1FollowUpParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V1_PCAP_FILE_NAME, 1, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}

TEST(TestPTPParsing, TestPTPv1DelayRequestParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V1_PCAP_FILE_NAME, 2, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}

TEST(TestPTPParsing, TestPTPv1DelayResponseParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V1_PCAP_FILE_NAME, 3, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}


TEST(TestPTPParsing, TestPTPv2DelayRequestParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V2_PCAP_FILE_NAME, PTP_V2_DELAY_REQ_PKT_IDX, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}

TEST(TestPTPParsing, TestPTPv2SyncParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V2_PCAP_FILE_NAME, PTP_V2_SYNC_PKT_IDX, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}

TEST(TestPTPParsing, TestPTPv2AnnounceParsing) 
{
    parser.Clear();
    ASSERT_TRUE(STATUS_OK == GetPCAPPacket(PTP_V2_PCAP_FILE_NAME, PTP_V2_ANNOUNCE_IDX, pktBuffer, &pktLen));
    ASSERT_TRUE(parser.Parse(pktBuffer, pktLen) == STATUS_OK);
}


TEST(TestGenericParsing, TestGenericPCAPSForCoverage) 
{
    struct dirent *ent;
    DIR *dir = opendir (g_pcapPath);
    
    ASSERT_TRUE(dir != NULL);

    std::cout << "Reading directory: " << std::string(g_pcapPath) << std::endl;

    while ((ent = readdir(dir)) != NULL) 
    {
        if((strcmp(ent->d_name, ".") == 0)||(strcmp(ent->d_name, "..") == 0))
        {
            continue;
        }
        
        char * ext = strrchr(ent->d_name, '.');
        if (!ext) 
        {
            continue;
        } 
        else if( (strcmp(ext+1, "pcap") != 0) && 
                 (strcmp(ext+1, "cap") != 0) )
        {
            continue;
        }

        char filepath[FILENAME_MAX];
        snprintf(filepath, sizeof(filepath), "%s/%s", g_pcapPath, ent->d_name);

        std::cout << "Processing: " << std::string(filepath) << std::endl;

        g_pcapHandle = pcap_open_offline(filepath, g_errBuf);

        if(g_pcapHandle == NULL)
        {
            closedir(dir);
            ASSERT_TRUE(g_pcapHandle != NULL);
        }
        
        struct pcap_pkthdr *header;
        const u_char *pkt_data;

        while(1 == pcap_next_ex(g_pcapHandle, &header, &pkt_data))
        {
            if(header->caplen <= BUFFER_SIZE)
            {
                memcpy(pktBuffer, pkt_data, header->caplen);
                parser.Parse(pktBuffer, (uint32_t)header->caplen);
            }
        }

        pcap_close(g_pcapHandle);
        g_pcapHandle = NULL;

    }
    closedir (dir);
}


//Deterministic, self-contained tests (no pcap files required).

TEST(TestIPV4Parsing, RejectsInvalidIHL)
{
    uint8_t ip[20];
    const uint8_t *pPayload = NULL;
    uint32_t payloadLen = 0;
    IPV4Parser ipParser;

    memset(ip, 0, sizeof(ip));

    ip[0] = 0x44; //version 4, IHL 4 (below minimum)
    EXPECT_EQ(STATUS_ERROR,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));

    ip[0] = 0x46; //IHL 6 needs a 24-byte header
    EXPECT_EQ(STATUS_ERROR,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));

    ip[0] = 0x45;
    EXPECT_EQ(STATUS_OK,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));
    EXPECT_EQ(0u, payloadLen);

    ip[3] = 40; //claims more data than was captured: clamp to captured bytes
    EXPECT_EQ(STATUS_OK,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));
    EXPECT_EQ(0u, payloadLen);

    ip[3] = 18; //total length smaller than the header
    EXPECT_EQ(STATUS_ERROR,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));
}

TEST(TestTCPParsing, ValidatesDataOffsetAndOptions)
{
    uint8_t seg[28];
    const uint8_t *pPayload = NULL;
    uint32_t payloadLen = 0;
    TCPParser tcpParser;

    memset(seg, 0, sizeof(seg));

    seg[12] = 0x40; //dataOffset 4
    EXPECT_EQ(STATUS_ERROR,
        tcpParser.Parse(seg, sizeof(seg), &pPayload, &payloadLen));

    seg[12] = 0x60; //dataOffset 6, but only 20 bytes captured
    EXPECT_EQ(STATUS_ERROR,
        tcpParser.Parse(seg, TCP_HDR_MIN_LEN_B, &pPayload, &payloadLen));

    seg[12] = 0x50; //minimum valid header, no options
    EXPECT_EQ(STATUS_OK,
        tcpParser.Parse(seg, TCP_HDR_MIN_LEN_B, &pPayload, &payloadLen));
    EXPECT_EQ(0u, payloadLen);
    EXPECT_EQ(0u, tcpParser.optionCount);

    seg[12] = 0x60;
    seg[20] = TCP_HDR_OPTION_KIND_MAX_SEG_SIZE;
    seg[21] = 4;
    seg[22] = 0x05;
    seg[23] = 0xB4;
    EXPECT_EQ(STATUS_OK,
        tcpParser.Parse(seg, sizeof(seg), &pPayload, &payloadLen));
    EXPECT_EQ(4u, payloadLen);
    ASSERT_EQ(1u, tcpParser.optionCount);
    EXPECT_EQ(2u, tcpParser.options[0].length);
    EXPECT_EQ(0x05, tcpParser.options[0].data[0]);
    EXPECT_EQ(0xB4, tcpParser.options[0].data[1]);

    seg[21] = 32; //option runs past the end of the header
    EXPECT_EQ(STATUS_ERROR,
        tcpParser.Parse(seg, sizeof(seg), &pPayload, &payloadLen));
}

TEST(TestIPv6Parsing, DispatchesIPv6UDPAndPTP)
{
    const uint32_t frameLen = 14 + IPV6_HDR_LEN_B + 8;
    uint8_t frame[frameLen];
    PktParser pktParser;

    memset(frame, 0, sizeof(frame));
    frame[12] = 0x86; //EtherType IPv6
    frame[13] = 0xDD;
    frame[14] = 0x60; //version 6
    frame[19] = 8; //IPv6 payload length
    frame[20] = IP_PROTOCOL_UDP;
    frame[54] = 0x1F; frame[55] = 0x40; //src port 8000
    frame[56] = 0x13; frame[57] = 0x88; //dst port 5000
    frame[59] = 8; //UDP length

    ASSERT_EQ(STATUS_OK, pktParser.Parse(frame, sizeof(frame)));
    EXPECT_TRUE(pktParser.ipv6Hdr.isValid);
    EXPECT_TRUE(pktParser.udpHdr.isValid);
    EXPECT_EQ(5000u, pktParser.udpHdr.dstPort);

    //The same frame addressed to PTP event port 319 is routed to PTPParser.
    frame[56] = 0x01;
    frame[57] = 0x3F;
    EXPECT_EQ(STATUS_ERROR,
        pktParser.Parse(frame, sizeof(frame))); //no PTP payload present
}

TEST(TestIGMPParsing, V3ReportSourceList)
{
    uint8_t msg[24];
    IGMPParser igmpParser;

    memset(msg, 0, sizeof(msg));
    msg[0] = IGMP_TYPE_V3_REPORT;
    msg[7] = 1; //one group record
    msg[8] = MODE_IS_INCLUDE;
    msg[9] = 0; //no auxiliary data
    msg[11] = 2; //two sources
    msg[12] = 239; msg[13] = 1; msg[14] = 2; msg[15] = 3;
    msg[16] = 10; msg[17] = 0; msg[18] = 0; msg[19] = 1;
    msg[20] = 10; msg[21] = 0; msg[22] = 0; msg[23] = 2;

    ASSERT_EQ(STATUS_OK, igmpParser.Parse(msg, sizeof(msg)));
    ASSERT_EQ(1u, igmpParser.v3Report.groupRecords.size());
    IGMPV3GroupRecord &rec = igmpParser.v3Report.groupRecords[0];
    EXPECT_EQ(MODE_IS_INCLUDE, rec.recordType);
    EXPECT_EQ(IPv4Address(239, 1, 2, 3), rec.mcastAddr);
    ASSERT_EQ(2u, rec.sources.size());
    EXPECT_EQ(IPv4Address(10, 0, 0, 1), rec.sources[0]);
    EXPECT_EQ(IPv4Address(10, 0, 0, 2), rec.sources[1]);

    IGMPParser otherParser;
    ASSERT_EQ(STATUS_OK, otherParser.Parse(msg, sizeof(msg)));
    EXPECT_TRUE(igmpParser.IsEqual(otherParser));
    rec.sources.clear();
    EXPECT_FALSE(igmpParser.IsEqual(otherParser));
}

TEST(TestChecksum16, OddLengthAndChainedSeed)
{
    const uint8_t oddData[] = {0x01, 0x02, 0x03};
    EXPECT_EQ(0xFBFDu, checksum16(0, oddData, sizeof(oddData)));

    const uint8_t firstHalf[] = {0x01, 0x02, 0x03, 0x04};
    const uint8_t secondHalf[] = {0x05};
    const uint8_t allData[] = {0x01, 0x02, 0x03, 0x04, 0x05};

    uint16_t firstChecksum = checksum16(0, firstHalf, sizeof(firstHalf));
    uint16_t chainedChecksum =
        checksum16(firstChecksum, secondHalf, sizeof(secondHalf));
    EXPECT_EQ(checksum16(0, allData, sizeof(allData)), chainedChecksum);
}

TEST(TestPTPParsing, TruncatedFramesRejected)
{
    uint8_t msg[64];
    PTPParser ptpParser;

    memset(msg, 0, sizeof(msg));

    EXPECT_EQ(STATUS_ERROR, ptpParser.Parse(msg, 0));
    EXPECT_EQ(STATUS_ERROR, ptpParser.Parse(msg, 1));

    msg[1] = 0x01; //PTPv1 needs a much longer header
    EXPECT_EQ(STATUS_ERROR, ptpParser.Parse(msg, 39));

    msg[1] = 0x02; //PTPv2
    msg[3] = 44; //msgLen = 44
    EXPECT_EQ(STATUS_ERROR, ptpParser.Parse(msg, 34));
    EXPECT_EQ(STATUS_ERROR, ptpParser.Parse(msg, 43));
    ASSERT_EQ(STATUS_OK, ptpParser.Parse(msg, 44));
    EXPECT_TRUE(ptpParser.isValid);
}

TEST(TestBuild, RejectsCapacityOverrun)
{
    uint8_t out[64];
    uint8_t unchanged[64];
    memset(out, 0xAA, sizeof(out));
    memcpy(unchanged, out, sizeof(out));

    EthParser ethParser;
    ethParser.isValid = true;
    ethParser.ethType = ETH_TYPE_IPV4;
    EXPECT_EQ(0u, ethParser.Build(out, 13, NULL, 0));
    EXPECT_EQ(0, memcmp(out, unchanged, sizeof(out)));
    EXPECT_EQ(14u, ethParser.Build(out, 14, NULL, 0));

    memset(out, 0xAA, sizeof(out));
    IPV4Parser ipParser;
    ipParser.isValid = true;
    EXPECT_EQ(0u, ipParser.Build(out, 19, NULL, 0));
    EXPECT_EQ(0, memcmp(out, unchanged, sizeof(out)));
    EXPECT_EQ(20u, ipParser.Build(out, 20, NULL, 0));

    PktParser pktParser;
    pktParser.Clear();
    pktParser.ethHdr.isValid = true;
    pktParser.ethHdr.ethType = ETH_TYPE_IPV4;
    pktParser.ipHdr.isValid = true;
    pktParser.udpHdr.isValid = true;

    uint8_t payload[100];
    memset(payload, 0, sizeof(payload));
    pktParser.payloadLen = sizeof(payload);
    EXPECT_EQ(0u, pktParser.Build(out, payload, sizeof(out)));
    pktParser.payloadLen = 0;
    EXPECT_EQ(42u, pktParser.Build(out, NULL, 42));
}

TEST(TestBuild, EthernetLengthMode)
{
    uint8_t out[ETH_MAX_PKT_LEN_B];
    uint8_t payload[32];
    for(size_t i = 0; i < sizeof(payload); i++)
    {
        payload[i] = (uint8_t)i;
    }

    PktParser pktParser;
    pktParser.Clear();
    pktParser.ethHdr.isValid = true;
    pktParser.SetEthernetLengthMode(true);
    pktParser.payloadLen = sizeof(payload);
    pktParser.SyncEthernetLength();

    EXPECT_FALSE(pktParser.ipHdr.isValid);
    EXPECT_FALSE(pktParser.udpHdr.isValid);
    EXPECT_EQ((uint16_t)sizeof(payload), pktParser.ethHdr.ethType);

    ASSERT_EQ(14u + sizeof(payload),
        pktParser.Build(out, payload, sizeof(out)));
    uint16_t lengthField = PACK_U16_ARR(out, 12);
    EXPECT_EQ((uint16_t)sizeof(payload), lengthField);
    EXPECT_EQ(0, memcmp(out + 14, payload, sizeof(payload)));
    EXPECT_EQ(sizeof(payload), pktParser.payloadLen);

    pktParser.payloadLen = ETH_MAX_LENGTH_FIELD_B + 1;
    EXPECT_EQ(0u, pktParser.Build(out, payload, sizeof(out)));
}

TEST(TestBuild, IPv4RawPayloadMode)
{
    uint8_t out[ETH_MAX_PKT_LEN_B];
    uint8_t payload[32];
    for(size_t i = 0; i < sizeof(payload); i++)
    {
        payload[i] = (uint8_t)(i + 1);
    }

    PktParser pktParser;
    pktParser.Clear();
    pktParser.ethHdr.isValid = true;
    pktParser.SetIPv4RawPayloadMode(true);
    pktParser.ipHdr.protocol = IP_PROTOCOL_EXPERIMENTAL;
    pktParser.payloadLen = sizeof(payload);
    pktParser.PayloadLenToPktLen();

    ASSERT_EQ(14u + 20u + sizeof(payload),
        pktParser.Build(out, payload, sizeof(out)));
    EXPECT_EQ(ETH_TYPE_IPV4, PACK_U16_ARR(out, 12));
    EXPECT_EQ((uint8_t)IP_PROTOCOL_EXPERIMENTAL, out[23]);
    EXPECT_EQ((uint16_t)(20u + sizeof(payload)), PACK_U16_ARR(out, 16));
    EXPECT_EQ(0u, checksum16(0, out + 14, 20));
    EXPECT_EQ(0, memcmp(out + 34, payload, sizeof(payload)));

    pktParser.ipHdr.protocol = IP_PROTOCOL_UDP;
    EXPECT_EQ(0u, pktParser.Build(out, payload, sizeof(out)));
}

TEST(TestBuild, FrameTypeSelection)
{
    uint8_t out[ETH_MAX_PKT_LEN_B];
    uint8_t payload[16];
    memset(payload, 0x33, sizeof(payload));

    PktParser pktParser;
    pktParser.Clear();
    pktParser.ethHdr.isValid = true;

    pktParser.SetFrameType(FRAME_TYPE_RAW_ETHERNET);
    EXPECT_EQ(FRAME_TYPE_RAW_ETHERNET, pktParser.GetFrameType());
    pktParser.payloadLen = sizeof(payload);
    pktParser.SyncEthernetLength();
    ASSERT_EQ(14u + sizeof(payload), pktParser.Build(out, payload, sizeof(out)));
    EXPECT_EQ((uint16_t)sizeof(payload), PACK_U16_ARR(out, 12));
    EXPECT_FALSE(pktParser.ipHdr.isValid);

    pktParser.SetFrameType(FRAME_TYPE_RAW_IPV4);
    EXPECT_EQ(FRAME_TYPE_RAW_IPV4, pktParser.GetFrameType());
    pktParser.ipHdr.protocol = 99;
    pktParser.payloadLen = sizeof(payload);
    pktParser.PayloadLenToPktLen();
    ASSERT_EQ(14u + 20u + sizeof(payload),
        pktParser.Build(out, payload, sizeof(out)));
    EXPECT_EQ((uint8_t)99, out[23]);
    EXPECT_FALSE(pktParser.udpHdr.isValid);

    pktParser.SetFrameType(FRAME_TYPE_UDP_IPV4);
    EXPECT_EQ(FRAME_TYPE_UDP_IPV4, pktParser.GetFrameType());
    EXPECT_EQ((uint8_t)IP_PROTOCOL_UDP, pktParser.ipHdr.protocol);
    EXPECT_TRUE(pktParser.udpHdr.isValid);
    pktParser.PayloadLenToPktLen();
    EXPECT_TRUE(pktParser.Build(out, payload, sizeof(out)) > 14u + 20u + sizeof(payload));
}

int main(int argc, char **argv)
{
    if(argc != 2)
    {
        std::cout << "Syntax: babyshark_tests <pcap_folder>" << std::endl;
        std::cout << "No pcap_folder specified -- searching default paths..." << std::endl;


        const char * searchPaths[] = 
        {
            "./pcaps"
        };

        struct stat sb;

        bool foundPath = false;
        for(size_t i = 0; i < sizeof(searchPaths)/sizeof(searchPaths[0]); i++)
        {
            if (stat(searchPaths[i], &sb) == 0 && (sb.st_mode & S_IFDIR))
            {
                snprintf(g_pcapPath, sizeof(g_pcapPath), "%s", searchPaths[i]);
                foundPath = true;
                break;
            }
        }

        if(foundPath)
        {
            std::cout << "Using default path " << std::string(g_pcapPath) << std::endl;
        }
        else
        {
            std::cout << "tests folder not found in default paths"<< std::endl;
            return -1;
        }
    }
    else
    {
        snprintf(g_pcapPath, sizeof(g_pcapPath), "%s", argv[1]);
    }

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
