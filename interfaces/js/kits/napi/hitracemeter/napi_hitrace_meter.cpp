/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <hilog/log.h>
#include "hitrace_meter.h"
#include "hitrace_meter_c.h"
#include "napi_hitrace_meter.h"

using namespace OHOS::HiviewDFX;
namespace {
enum ArgcNum {
    ARGC_ONE = 1,
    ARGC_TWO = 2,
    ARGC_THREE = 3,
    ARGC_FOURTH = 4,
    ARGC_FIVE = 5,
};

enum ArgIndex {
    ARG_FIRST = 0,
    ARG_SECOND = 1,
    ARG_THIRD = 2,
    ARG_FOURTH = 3,
    ARG_FIFTH = 4,
};

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002D33

#undef LOG_TAG
#define LOG_TAG "HITRACE_METER_JS"

using STR_NUM_PARAM_FUNC = std::function<bool(std::string, napi_value&)>;

bool TypeCheck(const napi_env& env, const napi_value& value, const napi_valuetype expectType)
{
    napi_valuetype valueType;
    napi_status status = napi_typeof(env, value, &valueType);
    if (status != napi_ok) {
        HILOG_ERROR(LOG_CORE, "Failed to get the type of the argument.");
        return false;
    }
    if (valueType != expectType) {
        HILOG_DEBUG(LOG_CORE, "Type of the parameter is invalid.");
        return false;
    }
    return true;
}

bool GetStringParam(const napi_env& env, const napi_value& value, std::string& dest)
{
    constexpr int nameMaxSize = 1024;
    char buf[nameMaxSize] = {0};
    size_t len = 0;
    napi_status status = napi_get_value_string_utf8(env, value, buf, nameMaxSize, &len);
    if (status != napi_ok) {
        HILOG_ERROR(LOG_CORE, "Failed to get string argument.");
        return false;
    }
    dest = std::string {buf};
    return true;
}

bool ParseStringParam(const napi_env& env, const napi_value& value, std::string& dest)
{
    if (TypeCheck(env, value, napi_string)) {
        if (GetStringParam(env, value, dest)) {
            return true;
        }
    } else if (TypeCheck(env, value, napi_undefined) || TypeCheck(env, value, napi_null)) {
        dest = "";
        return true;
    }
    return false;
}

bool ParseInt32Param(const napi_env& env, const napi_value& value, int& dest)
{
    if (!TypeCheck(env, value, napi_number)) {
        return false;
    }
    napi_status status = napi_get_value_int32(env, value, &dest);
    if (status != napi_ok) {
        HILOG_ERROR(LOG_CORE, "Failed to get int32 argument.");
        return false;
    }
    return true;
}

bool ParseInt64Param(const napi_env& env, const napi_value& value, int64_t& dest)
{
    if (!TypeCheck(env, value, napi_number)) {
        return false;
    }
    napi_status status = napi_get_value_int64(env, value, &dest);
    if (status != napi_ok) {
        HILOG_ERROR(LOG_CORE, "Failed to get int64 argument.");
        return false;
    }
    return true;
}

bool JsStrNumParamsFunc(napi_env& env, napi_callback_info& info, STR_NUM_PARAM_FUNC nativeCall)
{
    size_t argc = static_cast<size_t>(ARGC_TWO);
    napi_value argv[ARGC_TWO];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_TWO) {
        HILOG_ERROR(LOG_CORE, "Wrong number of parameters.");
        return false;
    }
    std::string name;
    if (!ParseStringParam(env, argv[ARG_FIRST], name)) {
        return false;
    }
    if (!nativeCall(name, argv[ARG_SECOND])) {
        return false;
    }
    return true;
}
}

static napi_value JSTraceStart(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    std::string name;
    if (!ParseStringParam(env, argv[ARG_FIRST], name)) {
        return nullptr;
    }
    int taskId = 0;
    if (!ParseInt32Param(env, argv[ARG_SECOND], taskId)) {
        return nullptr;
    }
    StartAsyncTraceEx(HITRACE_LEVEL_COMMERCIAL, HITRACE_TAG_APP, name, taskId, "", "");
    return nullptr;
}

static napi_value JSTraceFinish(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_TWO;
    napi_value argv[ARGC_TWO];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    (void)JsStrNumParamsFunc(env, info, [&env] (std::string name, napi_value& nValue) -> bool {
        int taskId = 0;
        if (!ParseInt32Param(env, nValue, taskId)) {
            return false;
        }
        FinishAsyncTraceEx(HITRACE_LEVEL_COMMERCIAL, HITRACE_TAG_APP, name, taskId);
        return true;
    });
    return nullptr;
}

static napi_value JSTraceCount(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_TWO;
    napi_value argv[ARGC_TWO];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    (void)JsStrNumParamsFunc(env, info, [&env] (std::string name, napi_value& nValue) -> bool {
        int64_t count = 0;
        if (!ParseInt64Param(env, nValue, count)) {
            return false;
        }
        CountTraceEx(HITRACE_LEVEL_COMMERCIAL, HITRACE_TAG_APP, name, count);
        return true;
    });
    return nullptr;
}

static napi_value JSStartSyncTrace(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    int32_t level;
    if (!ParseInt32Param(env, argv[ARG_FIRST], level)) {
        return nullptr;
    }

    std::string name;
    if (!ParseStringParam(env, argv[ARG_SECOND], name)) {
        return nullptr;
    }

    std::string customArgs;
    if (!ParseStringParam(env, argv[ARG_THIRD], customArgs)) {
        return nullptr;
    }

    StartTraceEx(static_cast<HiTraceOutputLevel>(level), HITRACE_TAG_APP, name, customArgs);
    return nullptr;
}

static napi_value JSFinishSyncTrace(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    int32_t level;
    if (!ParseInt32Param(env, argv[ARG_FIRST], level)) {
        return nullptr;
    }

    FinishTraceEx(static_cast<HiTraceOutputLevel>(level), HITRACE_TAG_APP);
    return nullptr;
}

static napi_value JSStartAsyncTrace(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FIVE;
    napi_value argv[ARGC_FIVE];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    int32_t level;
    if (!ParseInt32Param(env, argv[ARG_FIRST], level)) {
        return nullptr;
    }

    std::string name;
    if (!ParseStringParam(env, argv[ARG_SECOND], name)) {
        return nullptr;
    }

    int32_t taskId;
    if (!ParseInt32Param(env, argv[ARG_THIRD], taskId)) {
        return nullptr;
    }

    std::string customCategory;
    if (!ParseStringParam(env, argv[ARG_FOURTH], customCategory)) {
        return nullptr;
    }

    std::string customArgs;
    if (!ParseStringParam(env, argv[ARG_FIFTH], customArgs)) {
        return nullptr;
    }

    StartAsyncTraceEx(static_cast<HiTraceOutputLevel>(level), HITRACE_TAG_APP, 
                      name, taskId, customCategory, customArgs);
    return nullptr;
}

static napi_value JSFinishAsyncTrace(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    int32_t level;
    if (!ParseInt32Param(env, argv[ARG_FIRST], level)) {
        return nullptr;
    }

    std::string name;
    if (!ParseStringParam(env, argv[ARG_SECOND], name)) {
        return nullptr;
    }

    int32_t taskId;
    if (!ParseInt32Param(env, argv[ARG_THIRD], taskId)) {
        return nullptr;
    }

    FinishAsyncTraceEx(static_cast<HiTraceOutputLevel>(level), HITRACE_TAG_APP, name, taskId);
    return nullptr;
}

static napi_value JSCountTrace(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FIVE;
    napi_value argv[ARGC_FIVE];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    int32_t level;
    if (!ParseInt32Param(env, argv[ARG_FIRST], level)) {
        return nullptr;
    }

    std::string name;
    if (!ParseStringParam(env, argv[ARG_SECOND], name)) {
        return nullptr;
    }

    int64_t count;
    if (!ParseInt64Param(env, argv[ARG_THIRD], count)) {
        return nullptr;
    }

    CountTraceEx(static_cast<HiTraceOutputLevel>(level), HITRACE_TAG_APP, name, count);
    return nullptr;
}

static napi_value JSIsTraceEnabled(napi_env env, napi_callback_info info)
{
    IsTagEnabled(HITRACE_TAG_APP);
    return nullptr;
}

/*
 * function for module exports
 */
EXTERN_C_START
static napi_value HiTraceMeterInit(napi_env env, napi_value exports)
{
    napi_property_descriptor desc[] = {
        DECLARE_NAPI_FUNCTION("startTrace", JSTraceStart),
        DECLARE_NAPI_FUNCTION("finishTrace", JSTraceFinish),
        DECLARE_NAPI_FUNCTION("traceByValue", JSTraceCount),
        DECLARE_NAPI_FUNCTION("startSyncTrace", JSStartSyncTrace),
        DECLARE_NAPI_FUNCTION("finishSyncTrace", JSFinishSyncTrace),
        DECLARE_NAPI_FUNCTION("startAsyncTrace", JSStartAsyncTrace),
        DECLARE_NAPI_FUNCTION("finishAsyncTrace", JSFinishAsyncTrace),
        DECLARE_NAPI_FUNCTION("countTrace", JSCountTrace),
        DECLARE_NAPI_FUNCTION("isTraceEnabled", JSIsTraceEnabled),
    };
    NAPI_CALL(env, napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc));
    return exports;
}
EXTERN_C_END

/*
 * hiTraceMeter module definition
 */
static napi_module hitracemeter_module = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = HiTraceMeterInit,
    .nm_modname = "hiTraceMeter",
    .nm_priv = ((void *)0),
    .reserved = {0}
};

/*
 * Module registration
 */
extern "C" __attribute__((constructor)) void RegisterModule(void)
{
    napi_module_register(&hitracemeter_module);
}
