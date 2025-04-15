/*
 * Copyright (C) 2023-2024 Huawei Device Co., Ltd.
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

#include "hitrace_option.h"


namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
#ifdef LOG_DOMAIN
#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002D33
#endif
#ifdef LOG_TAG
#undef LOG_TAG
#define LOG_TAG "HitraceOption"
#endif

int32_t SetTelemetryAppName(const std::string& app)
{
    HILOG_INFO(LOG_CORE, "SetTelemetryAppName %{public}s", app);
}

int32_t AddTelemetryPid(const pid_t pid)
{
    HILOG_INFO(LOG_CORE, "AddTelemetryPid %{public}d", pid);
}

int32_t ClearTelemetryPid()
{
    HILOG_INFO(LOG_CORE, "ClearTelemetryPid");
}

int32_t FilterAppTrace(const std::string& app, int32_t pid)
{
    HILOG_INFO(LOG_CORE, "FilterAppTrace %{public}s %{public}d", app, pid);
}

} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS
