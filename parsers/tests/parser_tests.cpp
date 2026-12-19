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
#include "icmp_parser.h"
#include "icmpv6_parser.h"
#include "lldp_parser.h"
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

TEST(TestIPV4Parsing, FragmentMetadata)
{
    uint8_t ip[20];
    const uint8_t *pPayload = NULL;
    uint32_t payloadLen = 0;
    IPV4Parser ipParser;

    memset(ip, 0, sizeof(ip));
    ip[0] = 0x45; //version 4, IHL 5
    ip[3] = 20; //total length equals the header
    ip[4] = 0x12; //identification 0x1234
    ip[5] = 0x34;
    ip[6] = (IPV4_FLAG_MORE_FRAGMENTS << 5); //MF, offset high bits
    ip[7] = 2; //offset 2 * 8 = 16 bytes

    EXPECT_EQ(STATUS_OK,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));
    EXPECT_TRUE(ipParser.IsFragmented());
    EXPECT_TRUE(ipParser.MoreFragments());
    EXPECT_FALSE(ipParser.DontFragment());
    EXPECT_EQ(16u, ipParser.FragmentOffsetBytes());
    EXPECT_EQ(0x1234u, ipParser.identification);

    //A non-first fragment has a nonzero offset but no MF flag.
    ip[6] = 0;
    ip[7] = 3;
    EXPECT_EQ(STATUS_OK,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));
    EXPECT_TRUE(ipParser.IsFragmented());
    EXPECT_FALSE(ipParser.MoreFragments());
    EXPECT_EQ(24u, ipParser.FragmentOffsetBytes());

    //DF without an offset is not a fragment.
    ip[6] = (IPV4_FLAG_DONT_FRAGMENT << 5);
    ip[7] = 0;
    EXPECT_EQ(STATUS_OK,
        ipParser.Parse(ip, sizeof(ip), &pPayload, &payloadLen));
    EXPECT_FALSE(ipParser.IsFragmented());
    EXPECT_TRUE(ipParser.DontFragment());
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

TEST(TestIPv6Parsing, FragmentHeaderMetadata)
{
    const uint32_t frameLen = 14 + IPV6_HDR_LEN_B + IPV6_FRAGMENT_HDR_LEN_B;
    uint8_t frame[frameLen];
    PktParser pktParser;

    memset(frame, 0, sizeof(frame));
    frame[12] = 0x86; //EtherType IPv6
    frame[13] = 0xDD;
    frame[14] = 0x60; //version 6
    frame[19] = IPV6_FRAGMENT_HDR_LEN_B; //IPv6 payload length
    frame[20] = IPV6_NEXT_HEADER_FRAGMENT;

    //Fragment header: next header UDP, offset 1 (8 bytes), M=1, ID.
    frame[54] = IP_PROTOCOL_UDP;
    frame[56] = 0x00;
    frame[57] = 0x09; //offset 1 << 3, plus M
    frame[58] = 0x12;
    frame[59] = 0x34;
    frame[60] = 0x56;
    frame[61] = 0x78;

    ASSERT_EQ(STATUS_OK, pktParser.Parse(frame, sizeof(frame)));
    EXPECT_TRUE(pktParser.ipv6Hdr.isValid);
    EXPECT_TRUE(pktParser.ipv6Hdr.hasFragmentHeader);
    EXPECT_TRUE(pktParser.ipv6Hdr.IsFragment());
    EXPECT_TRUE(pktParser.IsFragment());
    EXPECT_FALSE(pktParser.udpHdr.isValid);
    EXPECT_EQ(IP_PROTOCOL_UDP, pktParser.ipv6Hdr.fragmentNextHeader);
    EXPECT_EQ(8u, pktParser.ipv6Hdr.FragmentOffsetBytes());
    EXPECT_TRUE(pktParser.ipv6Hdr.fragmentMore);
    EXPECT_EQ(0x12345678u, pktParser.ipv6Hdr.fragmentId);
}

TEST(TestUDPParsing, ClampsDeclaredLengthToCapturedData)
{
    uint8_t udp[12];
    const uint8_t *pPayload = NULL;
    uint32_t payloadLen = 0;
    UDPParser udpParser;

    memset(udp, 0, sizeof(udp));
    udp[4] = 0;
    udp[5] = 100; //declared length includes 92 bytes that were not captured

    EXPECT_EQ(STATUS_OK,
        udpParser.Parse(udp, sizeof(udp), &pPayload, &payloadLen));
    EXPECT_EQ(100u, udpParser.length);
    EXPECT_EQ(4u, payloadLen); //only the captured bytes are exposed

    udp[5] = 7; //a length below the 8-byte header is still invalid
    EXPECT_EQ(STATUS_ERROR,
        udpParser.Parse(udp, sizeof(udp), &pPayload, &payloadLen));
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

TEST(TestIGMPParsing, V3ReportAuxDataIsInWords)
{
    uint8_t msg[24];
    IGMPParser igmpParser;

    memset(msg, 0, sizeof(msg));
    msg[0] = IGMP_TYPE_V3_REPORT;
    msg[7] = 1; //one group record
    msg[8] = MODE_IS_INCLUDE;
    msg[9] = 1; //one 32-bit word of auxiliary data
    msg[11] = 1; //one source
    msg[12] = 239; msg[13] = 1; msg[14] = 2; msg[15] = 3;
    msg[16] = 10; msg[17] = 0; msg[18] = 0; msg[19] = 1;
    msg[20] = 0xAA; msg[21] = 0xBB; msg[22] = 0xCC; msg[23] = 0xDD;

    ASSERT_EQ(STATUS_OK, igmpParser.Parse(msg, sizeof(msg)));
    ASSERT_EQ(1u, igmpParser.v3Report.groupRecords.size());
    IGMPV3GroupRecord &rec = igmpParser.v3Report.groupRecords[0];
    ASSERT_EQ(1u, rec.sources.size());
    EXPECT_EQ(IPv4Address(10, 0, 0, 1), rec.sources[0]);

    //The same record with a two-word auxiliary field is too short.
    msg[9] = 2;
    EXPECT_EQ(STATUS_ERROR, igmpParser.Parse(msg, sizeof(msg)));
}

TEST(TestIGMPParsing, V3QueryIntervalIsCentiseconds)
{
    uint8_t msg[13];
    IGMPParser igmpParser;

    memset(msg, 0, sizeof(msg));
    msg[0] = IGMP_TYPE_V2_V3_QUERY;
    msg[9] = 1; //QQIC = 1 -> 100 centiseconds

    ASSERT_EQ(STATUS_OK, igmpParser.Parse(msg, sizeof(msg)));
    EXPECT_EQ(100u, igmpParser.queryIntervalCS);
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

TEST(TestPTPParsing, CorrectionFieldSignExtension)
{
    uint8_t msg[34];
    PTPParser ptpParser;

    memset(msg, 0, sizeof(msg));
    msg[0] = PTP_V2_MSG_TYPE_SIGNALING;
    msg[1] = 0x02; //PTPv2
    msg[3] = sizeof(msg); //msgLen

    //0xFFFFFFFFFFFF is -1 ns, plus 0.5 ns in the fractional field.
    memset(&msg[8], 0xFF, 6);
    msg[14] = 0x80;
    msg[15] = 0x00;

    ASSERT_EQ(STATUS_OK, ptpParser.Parse(msg, sizeof(msg)));
    EXPECT_DOUBLE_EQ(-0.5, ptpParser.v2.hdr.correctionFieldNS);

    //1 ns plus 0.5 ns remains positive.
    memset(&msg[8], 0, 6);
    msg[13] = 0x01;
    ASSERT_EQ(STATUS_OK, ptpParser.Parse(msg, sizeof(msg)));
    EXPECT_DOUBLE_EQ(1.5, ptpParser.v2.hdr.correctionFieldNS);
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

TEST(TestICMPParsing, EchoRequestAndErrorPaths)
{
    uint8_t msg[8];
    ICMPParser icmpParser;

    memset(msg, 0, sizeof(msg));
    msg[0] = ICMP_TYPE_ECHO_REQUEST;
    msg[4] = 0x12; msg[5] = 0x34; //id
    msg[6] = 0x00; msg[7] = 0x01; //seq
    uint16_t csum = checksum16(0, msg, sizeof(msg));
    msg[2] = UNPACK_U16(csum, 0);
    msg[3] = UNPACK_U16(csum, 1);

    ASSERT_EQ(STATUS_OK, icmpParser.Parse(msg, sizeof(msg)));
    EXPECT_TRUE(icmpParser.isValid);
    EXPECT_EQ(ICMP_TYPE_ECHO_REQUEST, icmpParser.type);
    EXPECT_TRUE(icmpParser.hasIdSeq);
    EXPECT_EQ(0x1234u, icmpParser.id);
    EXPECT_EQ(0x0001u, icmpParser.seq);

    //Truncated header.
    EXPECT_EQ(STATUS_ERROR, icmpParser.Parse(msg, ICMP_HDR_MIN_LEN_B - 1));

    //Corrupted checksum.
    msg[7] = 0x02;
    EXPECT_EQ(STATUS_ERROR, icmpParser.Parse(msg, sizeof(msg)));
}

TEST(TestICMPParsing, DestUnreachableEmbedsIPv4Header)
{
    uint8_t msg[ICMP_HDR_MIN_LEN_B + 20];
    ICMPParser icmpParser;
    memset(msg, 0, sizeof(msg));

    msg[0] = ICMP_TYPE_DEST_UNREACHABLE;
    msg[1] = 1;

    uint8_t *ip = &msg[ICMP_HDR_MIN_LEN_B];
    ip[0] = 0x45;
    ip[8] = 64;
    ip[9] = IP_PROTOCOL_UDP;
    ip[12] = 10; ip[15] = 1;
    ip[16] = 10; ip[19] = 2;

    uint16_t csum = checksum16(0, msg, sizeof(msg));
    msg[2] = UNPACK_U16(csum, 0);
    msg[3] = UNPACK_U16(csum, 1);

    ASSERT_EQ(STATUS_OK, icmpParser.Parse(msg, sizeof(msg)));
    EXPECT_TRUE(icmpParser.hasEmbedded);
    EXPECT_EQ((uint8_t)IP_PROTOCOL_UDP, icmpParser.embeddedProtocol);
    EXPECT_EQ(IPv4Address(10, 0, 0, 1), icmpParser.embeddedSrc);
    EXPECT_EQ(IPv4Address(10, 0, 0, 2), icmpParser.embeddedDst);
}

TEST(TestICMPv6Parsing, EchoRequestChecksumAndNeighborSolicitation)
{
    uint8_t srcBytes[IPV6_ADDRESS_SIZE] = {0};
    uint8_t dstBytes[IPV6_ADDRESS_SIZE] = {0};
    IPv6Address src, dst;
    srcBytes[0] = 0xfe; srcBytes[1] = 0x80; srcBytes[15] = 0x01;
    dstBytes[0] = 0xfe; dstBytes[1] = 0x80; dstBytes[15] = 0x02;
    src.FromByteArray(srcBytes);
    dst.FromByteArray(dstBytes);

    uint8_t msg[8];
    ICMPv6Parser icmpv6Parser;
    memset(msg, 0, sizeof(msg));
    msg[0] = ICMPV6_TYPE_ECHO_REQUEST;
    msg[5] = 0x01; //id
    msg[7] = 0x02; //seq

    uint8_t pseudo[40];
    src.ToByteArray(&pseudo[0]);
    dst.ToByteArray(&pseudo[16]);
    UNPACK_U32_ARR(pseudo, 32, sizeof(msg));
    pseudo[36] = 0; pseudo[37] = 0; pseudo[38] = 0;
    pseudo[39] = IP_PROTOCOL_ICMPV6;
    uint16_t sum = checksum16(0, pseudo, sizeof(pseudo));
    sum = checksum16(sum, msg, sizeof(msg));
    msg[2] = UNPACK_U16(sum, 0);
    msg[3] = UNPACK_U16(sum, 1);

    ASSERT_EQ(STATUS_OK, icmpv6Parser.Parse(msg, sizeof(msg), src, dst));
    EXPECT_TRUE(icmpv6Parser.isValid);
    EXPECT_TRUE(icmpv6Parser.hasIdSeq);
    EXPECT_EQ(1u, icmpv6Parser.id);
    EXPECT_EQ(2u, icmpv6Parser.seq);

    //Corrupted checksum.
    msg[7] = 0x03;
    EXPECT_EQ(STATUS_ERROR, icmpv6Parser.Parse(msg, sizeof(msg), src, dst));

    //Neighbor Solicitation carries a 16-byte target address.
    uint8_t ns[8 + IPV6_ADDRESS_SIZE];
    memset(ns, 0, sizeof(ns));
    ns[0] = ICMPV6_TYPE_NEIGHBOR_SOLICITATION;
    memcpy(&ns[8], dstBytes, IPV6_ADDRESS_SIZE);
    //The pseudo-header length must match the NS message length.
    UNPACK_U32_ARR(pseudo, 32, sizeof(ns));
    uint16_t nsSum = checksum16(0, pseudo, sizeof(pseudo));
    nsSum = checksum16(nsSum, ns, sizeof(ns));
    ns[2] = UNPACK_U16(nsSum, 0);
    ns[3] = UNPACK_U16(nsSum, 1);

    ASSERT_EQ(STATUS_OK, icmpv6Parser.Parse(ns, sizeof(ns), src, dst));
    EXPECT_TRUE(icmpv6Parser.hasTarget);
    EXPECT_EQ(dst, icmpv6Parser.target);
}

TEST(TestLLDPParsing, MinimalLldpduAndMissingEndTlv)
{
    uint8_t msg[64];
    LLDPParser lldpParser;
    uint32_t off = 0;

    //Chassis ID TLV: subtype 4 (MAC) + 6 address bytes.
    msg[off++] = (uint8_t)(LLDP_TLV_CHASSIS_ID << 1);
    msg[off++] = 7;
    msg[off++] = 4;
    for(uint8_t i = 0; i < 6; i++)
    {
        msg[off++] = (uint8_t)(0x10 + i);
    }

    //Port ID TLV: subtype 5 (interface name) + "eth0".
    msg[off++] = (uint8_t)(LLDP_TLV_PORT_ID << 1);
    msg[off++] = 5;
    msg[off++] = 5;
    memcpy(&msg[off], "eth0", 4);
    off += 4;

    //TTL TLV.
    msg[off++] = (uint8_t)(LLDP_TLV_TTL << 1);
    msg[off++] = 2;
    msg[off++] = 0;
    msg[off++] = 120;

    //End of LLDPDU TLV.
    msg[off++] = 0;
    msg[off++] = 0;

    ASSERT_EQ(STATUS_OK, lldpParser.Parse(msg, off));
    EXPECT_TRUE(lldpParser.isValid);
    EXPECT_EQ(4u, lldpParser.chassisIdSubtype);
    ASSERT_EQ(6u, lldpParser.chassisId.size());
    EXPECT_EQ(5u, lldpParser.portIdSubtype);
    EXPECT_EQ(120u, lldpParser.ttlS);
    EXPECT_EQ(std::string("eth0"),
        LLDPIdToString(lldpParser.portIdSubtype, lldpParser.portId));

    //A frame without the End TLV is rejected.
    EXPECT_EQ(STATUS_ERROR, lldpParser.Parse(msg, off - 2));
}

int main(int argc, char **argv)
{
    // CTest passes GoogleTest flags (such as --gtest_filter) to the test
    // binary, so only a non-flag argument selects the pcap folder.
    const char * pcapFolder = NULL;
    for(int i = 1; i < argc; i++)
    {
        if(argv[i][0] != '-')
        {
            pcapFolder = argv[i];
        }
    }

    if(pcapFolder == NULL)
    {
        std::cout << "Syntax: babyshark_tests [<pcap_folder>] [gtest flags]" << std::endl;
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
        snprintf(g_pcapPath, sizeof(g_pcapPath), "%s", pcapFolder);
    }

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
