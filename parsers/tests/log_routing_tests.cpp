/*
The MIT License (MIT)

Copyright (c) 2026 David Verbree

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
#include "logstore.h"
#include <gtest/gtest.h>
#include <string>

TEST(LogRouting, LibraryEventsReachLogStore)
{
    GetLogStore().Clear();
    Data data;

    pcap_iface_mgr::InterfaceSession* session = nullptr;
    for(size_t idx = 0; idx < data.InterfaceCount(); idx++)
    {
        if(data.InterfaceAt(idx).name == "lo")
        {
            session = data.SessionAt(idx);
            break;
        }
    }
    if(session == nullptr)
    {
        GTEST_SKIP() << "loopback interface is not available";
    }

    const uint64_t before = GetLogStore().Revision();
    // Sending an empty frame emits an InjectionFailure event from the library
    // without requiring capture privileges.
    (void)session->send(nullptr, 0);

    const std::vector<LogRecord> records = GetLogStore().Snapshot();
    ASSERT_FALSE(records.empty());
    EXPECT_GE(GetLogStore().Revision(), before + 1);

    const LogRecord& last = records.back();
    EXPECT_EQ(last.severity, LogSeverity::Error);
    EXPECT_EQ(last.module, "pcap_iface_mgr");
    EXPECT_NE(last.message.find("send requires a non-empty frame"),
        std::string::npos);
}
