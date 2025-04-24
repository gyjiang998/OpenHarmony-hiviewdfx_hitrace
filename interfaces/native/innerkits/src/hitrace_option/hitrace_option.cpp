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

#include "hitrace_option/hitrace_option.h"
#include <fstream>
#include <ios>
#include "hilog/log.h"

#include "parameters.h"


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

const std::string TELEMETRY_APP_PARAM = "persist.hiviewdfx.hitrace.telemetry.app";
const std::string SET_EVENT_PID = "/sys/kernel/tracing/set_event_pid";
const std::string DEBUG_SET_EVENT_PID = "/sys/kernel/debug/tracing/set_event_pid";


bool WriteStrToFileInner(const std::string& filename, const std::string& str)
{
    std::ofstream out;
    out.open(filename, std::ios::out);
    if (out.fail()) {
        HILOG_ERROR(LOG_CORE, "WriteStrToFile1: %{public}s open failed.", filename.c_str());
        return false;
    }
    out << str;
    if (out.bad()) {
        HILOG_ERROR(LOG_CORE, "WriteStrToFile2: %{public}s write failed.", filename.c_str());
        out.close();
        return false;
    }
    out.flush();
    out.close();
    return true;
}

std::string ReadFileInner(const std::string& filename)
{
    std::ifstream fileIn(filename.c_str());
    if (!fileIn.is_open()) {
        HILOG_ERROR(LOG_CORE, "ReadFile: %{public}s open failed.", filename.c_str());
        return "";
    }
    std::string str((std::istreambuf_iterator<char>(fileIn)), std::istreambuf_iterator<char>());
    fileIn.close();
    return str;
}

int32_t SetTelemetryAppName(const std::string& app)
{
    if (OHOS::system::SetParameter(TELEMETRY_APP_PARAM, app)) {
        HILOG_INFO(LOG_CORE, "SetTelemetryAppName1 %{public}s success", app.c_str());
        return 1;
    } else {
        HILOG_INFO(LOG_CORE, "SetTelemetryAppName2 %{public}s fail", app.c_str());
        return 0;
    }
}

int32_t AddTelemetryPid(const pid_t pid)
{
    std::string pidStr = std::to_string(pid);
    if (WriteStrToFileInner(DEBUG_SET_EVENT_PID, pidStr)) {
        HILOG_INFO(LOG_CORE, "AddTelemetryPid1 %{public}s success", pidStr.c_str());
        return 1;
    }

    if (WriteStrToFileInner(SET_EVENT_PID, pidStr)) {
        HILOG_INFO(LOG_CORE, "AddTelemetryPid2 %{public}s success", pidStr.c_str());
        return 1;
    }

    HILOG_INFO(LOG_CORE, "AddTelemetryPid3 %{public}s fail", pidStr.c_str());
    return 0;
}

int32_t ClearTelemetryPid()
{
    if (WriteStrToFileInner(DEBUG_SET_EVENT_PID, "")) {
        HILOG_INFO(LOG_CORE, "ClearTelemetryPid1 success");
        return 1;
    }

    if (WriteStrToFileInner(SET_EVENT_PID, "")) {
        HILOG_INFO(LOG_CORE, "ClearTelemetryPid2 success");
        return 1;
    }

    HILOG_INFO(LOG_CORE, "ClearTelemetryPid3 fail");
    return 0;
}

int32_t FilterAppTrace(const std::string& app, pid_t pid)
{
    HILOG_INFO(LOG_CORE, "FilterAppTrace %{public}s %{public}d", app.c_str(), pid);
    uint64_t paramPid = OHOS::system::GetUintParameter<uint64_t>(TELEMETRY_APP_PARAM, 0);
    if (paramPid == static_cast<uint64_t>(pid)) {
        return AddTelemetryPid(pid);
    }
    else {
        return 1;
    }
}

} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS
