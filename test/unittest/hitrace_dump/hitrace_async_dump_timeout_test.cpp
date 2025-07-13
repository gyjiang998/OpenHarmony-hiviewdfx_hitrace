/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <string>

#include "hitrace_dump.h"
#include "trace_file_utils.h"

namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
using namespace testing::ext;
class HitraceAsyncDumpTimeoutTest : public testing::Test {
public:
    static void SetUpTestCase(void)
    {
        system("service_control stop hiview");
    }

    static void TearDownTestCase(void)
    {
        system("service_control start hiview");
    }

    void SetUp();
    void TearDown() {}
};

void HitraceAsyncDumpTimeoutTest::SetUp()
{
    CloseTrace();
}

namespace {
/**
 * @tc.name: DumpTraceAsyncTimeoutTest001
 * @tc.desc: Test DumpTraceAsync func, execute without 5 seconds timeout
 * @tc.type: FUNC
 */
HWTEST_F(HitraceAsyncDumpTimeoutTest, DumpTraceAsyncTimeoutTest001, TestSize.Level2)
{
    const std::vector<std::string> tagGroups = {"scene_performance"};
    ASSERT_TRUE(OpenTrace(tagGroups) == TraceErrorCode::SUCCESS);

    std::function<void(TraceRetInfo)> func = [](TraceRetInfo traceInfo) {
        EXPECT_GT(traceInfo.outputFiles.size(), 0);
        for (auto& file : traceInfo.outputFiles) {
            GTEST_LOG_(INFO) << "output: " << file.filename << " file size : " << file.fileSize;
            EXPECT_EQ(file.fileSize, GetFileSize(file.filename));
        }
    };
    auto ret = DumpTraceAsync(0, 0, func);
    EXPECT_EQ(ret.errorCode, TraceErrorCode::SUCCESS);
    for (auto file : ret.outputFiles) {
        GTEST_LOG_(INFO) << "interface return file : " << file.filename << " file size : " << file.fileSize;
    }
    ret = DumpTraceAsync(0, 0, func);
    EXPECT_EQ(ret.errorCode, TraceErrorCode::SUCCESS);
    for (auto file : ret.outputFiles) {
        GTEST_LOG_(INFO) << "interface return file : " << file.filename << " file size : " << file.fileSize;
    }
    sleep(15); // 15 : wait 15 seconds to avoid crash in SIGPIPE
    // Close trace after async dump
    ASSERT_TRUE(CloseTrace() == TraceErrorCode::SUCCESS);
}
} // namespace
} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS