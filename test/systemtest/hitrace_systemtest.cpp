/*
 * Copyright (C) 2023 Huawei Device Co., Ltd.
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

#include <fstream>
#include <gtest/gtest.h>
#include <string>
#include <unistd.h>

using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace HiviewDFX {
class HitraceSystemTest : public testing::Test {
public:
    static void SetUpTestCase(void) {}
    static void TearDownTestCase(void) {}
    void SetUp() {}
    void TearDown() {}
};

static void ExecuteTraceRecordCmd(const bool isStart)
{
    string hitraceRecordCmd = "";
    if (isStart) {
        hitraceRecordCmd = "hitrace --trace_begin --record ace ark app ohos ability graphic sched freq -b 204800";
    } else {
        hitraceRecordCmd = "hitrace --trace_finish --record";
    }
    system(hitraceRecordCmd.c_str());
}

static bool IsTracingOn()
{
    ifstream tracingOnFile("/sys/kernel/tracing/tracing_on");
    if (!tracingOnFile.is_open()) {
        std::cout << "Failed to open /sys/kernel/tracing/tracing_on" << std::endl;
        return false;
    }

    string content;
    getline(tracingOnFile, content);
    return content == "1";
}

/**
 * @tc.name: HitraceSystemTest_001
 * @tc.desc: when excute hitrace long time record, check tracing_on switcher status
 * @tc.type: FUNC
 */
HWTEST_F(HitraceSystemTest, HitraceSystemTest_001, TestSize.Level2)
{
    std::cout << "HitraceSystemTest001: Start" << std::endl;
    ExecuteTraceRecordCmd(true);
    int testCnt = 10000;
    while (testCnt > 0) {
        ASSERT_TRUE(IsTracingOn()) << "tracing_on switcher status is not 1";
        usleep(10);
        testCnt--;
    }
    ExecuteTraceRecordCmd(false);
    std::cout << "HitraceSystemTest001: Finish" << std::endl;
}
} // namespace HiviewDFX
} // namespace OHOS
