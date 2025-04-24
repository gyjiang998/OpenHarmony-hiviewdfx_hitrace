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

HWTEST_F(HitraceOptionTest, HitraceOptionTest001, TestSize.Level1)
{
    EXPECT_EQ(SetTelemetryAppName("com.test.app"), 1);
}

HWTEST_F(HitraceOptionTest, HitraceOptionTest002, TestSize.Level1)
{
    EXPECT_EQ(AddTelemetryPid(1), 1);
}

HWTEST_F(HitraceOptionTest, HitraceOptionTest003, TestSize.Level1)
{
    EXPECT_EQ(ClearTelemetryPid(), 1);
}

HWTEST_F(HitraceOptionTest, HitraceOptionTest004, TestSize.Level1)
{
    EXPECT_EQ(FilterAppTrace("com.test.app", 0), 1);
}

} // namespace HitraceTest
} // namespace HiviewDFX
} // namespace OHOS
