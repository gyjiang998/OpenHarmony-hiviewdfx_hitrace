/*
 * Copyright (C) 2025-2025 Huawei Device Co., Ltd.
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
#include <ios>
#include "parameters.h"
#include "hitrace_option/hitrace_option.h"
#include <gtest/gtest.h>

using namespace testing::ext;
using namespace OHOS::HiviewDFX::Hitrace;

namespace OHOS {
namespace HiviewDFX {
namespace HitraceTest {

#ifdef LOG_DOMAIN
#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002D33
#endif
#ifdef LOG_TAG
#undef LOG_TAG
#define LOG_TAG "HitraceOptionTest"
#endif

const std::string TELEMETRY_APP_PARAM = "persist.hiviewdfx.hitrace.telemetry.app";
const std::string SET_EVENT_PID = "/sys/kernel/tracing/set_event_pid";
const std::string DEBUG_SET_EVENT_PID = "/sys/kernel/debug/tracing/set_event_pid";

class HitraceOptionTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp();
    void TearDown();
};

void HitraceOptionTest::SetUpTestCase() { }

void HitraceOptionTest::TearDownTestCase() { }

void HitraceOptionTest::SetUp() { }

void HitraceOptionTest::TearDown() { }

bool WriteStrToFile(const std::string& filename, const std::string& str)
{
    std::ofstream out;
    out.open(filename, std::ios::out);
    if (out.fail()) {
        return false;
    }
    out << str;
    if (out.bad()) {
        out.close();
        return false;
    }
    out.flush();
    out.close();
    return true;
}

std::string ReadFile(const std::string& filename)
{
    std::ifstream fileIn(filename.c_str());
    if (!fileIn.is_open()) {
        return "";
    }
    std::string str((std::istreambuf_iterator<char>(fileIn)), std::istreambuf_iterator<char>());
    fileIn.close();
    return str;
}

HWTEST_F(HitraceOptionTest, SetTelemetryAppNameTest, TestSize.Level1)
{
    OHOS::system::SetParameter(TELEMETRY_APP_PARAM, "a");
    std::string param = "";
    EXPECT_EQ(OHOS::system::GetParameter(TELEMETRY_APP_PARAM, param), "a");
    ASSERT_EQ(param, "a");

    EXPECT_EQ(SetTelemetryAppName("com.test.app"), 1);
    EXPECT_EQ(OHOS::system::GetParameter(TELEMETRY_APP_PARAM, param), "com.test.app");
    EXPECT_EQ(param, "com.test.app");
}

HWTEST_F(HitraceOptionTest, AddTelemetryPid, TestSize.Level1)
{
    WriteStrToFile(SET_EVENT_PID, "");
    ASSERT_EQ(ReadFile(SET_EVENT_PID), "a");
    ASSERT_EQ(ReadFile(DEBUG_SET_EVENT_PID), "a");

    EXPECT_EQ(AddTelemetryPid(1), 1);
    EXPECT_EQ(ReadFile(SET_EVENT_PID), "1");
    EXPECT_EQ(ReadFile(DEBUG_SET_EVENT_PID), "1");

    pid_t pid = getpid();
    EXPECT_EQ(AddTelemetryPid(pid), 1);
    EXPECT_EQ(ReadFile(SET_EVENT_PID), "1 " + std::to_string(pid));
    EXPECT_EQ(ReadFile(DEBUG_SET_EVENT_PID), "1 " + std::to_string(pid));
}

HWTEST_F(HitraceOptionTest, ClearTelemetryPid, TestSize.Level1)
{
    WriteStrToFile(SET_EVENT_PID, "1");
    ASSERT_EQ(ReadFile(SET_EVENT_PID), "1");
    ASSERT_EQ(ReadFile(DEBUG_SET_EVENT_PID), "1");

    EXPECT_EQ(ClearTelemetryPid(), 1);
    EXPECT_EQ(ReadFile(SET_EVENT_PID), "");
    EXPECT_EQ(ReadFile(DEBUG_SET_EVENT_PID), "");
}

HWTEST_F(HitraceOptionTest, FilterAppTrace, TestSize.Level1)
{
    OHOS::system::SetParameter(TELEMETRY_APP_PARAM, "");
    std::string param = "abc";
    ASSERT_EQ(OHOS::system::GetParameter(TELEMETRY_APP_PARAM, param), "");
    ASSERT_EQ(param, "");
    WriteStrToFile(SET_EVENT_PID, "");

    EXPECT_EQ(FilterAppTrace("com.test.app", 1), 0);
    EXPECT_EQ(ReadFile(SET_EVENT_PID), "");

    OHOS::system::SetParameter(TELEMETRY_APP_PARAM, "com.test.app");
    ASSERT_EQ(OHOS::system::GetParameter(TELEMETRY_APP_PARAM, param), "com.test.app");
    ASSERT_EQ(param, "com.test.app");
    EXPECT_EQ(FilterAppTrace("com.test.app", 1), 1);
    EXPECT_EQ(ReadFile(SET_EVENT_PID), "1");
}

} // namespace HitraceTest
} // namespace HiviewDFX
} // namespace OHOS
