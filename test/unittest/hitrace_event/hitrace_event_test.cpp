/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include <ctime>
#include <gtest/gtest.h>
#include <securec.h>
#include <string>
#include <vector>

#include "hitrace_event_listener.h"
#include "hisysevent_manager.h"

using namespace OHOS::HiviewDFX;
using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace HiviewDFX {
class HitraceEventTest : public testing::Test {
public:
    static void SetUpTestCase(void) {}
    static void TearDownTestCase(void) {}
    void SetUp() {}
    void TearDown() {}
};

/**
 * @tc.name: HitraceEventTest001
 * @tc.desc: test ReportHitraceEvent
 * @tc.type: FUNC
 */
HWTEST_F(HitraceEventTest, HitraceEventTest001, TestSize.Level2)
{
    TraceSysEventParams traceEventParams;
    traceEventParams.caller = "CMD";
    traceEventParams.opt = "RecordingLongDump";
    traceEventParams.tags = "app";
    traceEventParams.clockType = "boot";
    traceEventParams.errorMessage = "None";
    std::shared_ptr<HitraceEventListener> traceListener = std::make_shared<HitraceEventListener>();
    ListenerRule tagRule("PROFILER", "HITRACE_USAGE", RuleType::WHOLE_WORD);
    std::vector<ListenerRule> sysRules;
    sysRules.push_back(tagRule);
    HiSysEventManager::AddListener(traceListener, sysRules);
    traceListener->SetEvent(traceEventParams);
    HiSysEventWrite(OHOS::HiviewDFX::HiSysEvent::Domain::PROFILER, "HITRACE_USAGE",
        OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
        "OPT", traceEventParams.opt,
        "CALLER", traceEventParams.caller,
        "TRACE_TAG", traceEventParams.tags,
        "CLOCK_TYPE", traceEventParams.clockType,
        "ERROR_MESSAGE", traceEventParams.errorMessage);
    ASSERT_TRUE(traceListener->CheckKeywordInReasons());
    HiSysEventManager::RemoveListener(traceListener);
}
} // namespace HiviewDFX
} // namespace OHOS
