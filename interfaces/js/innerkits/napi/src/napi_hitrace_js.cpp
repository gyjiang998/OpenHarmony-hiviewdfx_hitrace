/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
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

#include "napi_hitrace_init.h"

#include "hilog/log.h"

using namespace OHOS::HiviewDFX;

namespace {
    constexpr HiLogLabel LABEL = { LOG_CORE, 0xD002D03, "HiTrace_NAPI" };
    constexpr size_t ONE_PARAMETER   = 1;
    constexpr size_t TWO_PARAMETERS   = 2;
    constexpr size_t FOUR_PARAMETERS  = 4;
}

static napi_value HiTraceBegin(napi_env env, napi_callback_info info)
{
    size_t paramNum = TWO_PARAMETERS;
    napi_value params[TWO_PARAMETERS] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));
    HiLog::Error(LABEL, "HiTraceBegin");

    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceEnd(napi_env env, napi_callback_info info)
{
    size_t paramNum = ONE_PARAMETER;
    napi_value params[ONE_PARAMETER] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));

    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceGetId(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceSetId(napi_env env, napi_callback_info info)
{
    size_t paramNum = ONE_PARAMETER;
    napi_value params[ONE_PARAMETER] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));

    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceClearId(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceCreateSpan(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceTracePoint(napi_env env, napi_callback_info info)
{
    size_t paramNum = FOUR_PARAMETERS;
    napi_value params[FOUR_PARAMETERS] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));

    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceIdIsValid(napi_env env, napi_callback_info info)
{
    size_t paramNum = ONE_PARAMETER;
    napi_value params[ONE_PARAMETER] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));

    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceIdIsFlagEnabled(napi_env env, napi_callback_info info)
{
    size_t paramNum = TWO_PARAMETERS;
    napi_value params[TWO_PARAMETERS] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));

    napi_value result = nullptr;
    return result;
}

static napi_value HiTraceIdEnableFlag(napi_env env, napi_callback_info info)
{
    size_t paramNum = TWO_PARAMETERS;
    napi_value params[TWO_PARAMETERS] = {0};
    napi_value thisArg = nullptr;
    void* data = nullptr;
    NAPI_CALL(env, napi_get_cb_info(env, info, &paramNum, params, &thisArg, &data));

    napi_value result = nullptr;
    return result;
}

EXTERN_C_START
static napi_value TraceNapiInit(napi_env env, napi_value exports)
{
    napi_property_descriptor desc[] = {
        DECLARE_NAPI_FUNCTION("begin", HiTraceBegin),
        DECLARE_NAPI_FUNCTION("end", HiTraceEnd),
        DECLARE_NAPI_FUNCTION("getId", HiTraceGetId),
        DECLARE_NAPI_FUNCTION("setId", HiTraceSetId),
        DECLARE_NAPI_FUNCTION("clearId", HiTraceClearId),
        DECLARE_NAPI_FUNCTION("createSpan", HiTraceCreateSpan),
        DECLARE_NAPI_FUNCTION("tracepoint", HiTraceTracePoint),
        DECLARE_NAPI_FUNCTION("isValid", HiTraceIdIsValid),
        DECLARE_NAPI_FUNCTION("isFlagEnabled", HiTraceIdIsFlagEnabled),
        DECLARE_NAPI_FUNCTION("enableFlag", HiTraceIdEnableFlag),
    };
    NAPI_CALL(env, napi_define_properties(env, exports, sizeof(desc) / sizeof(napi_property_descriptor), desc));

    // init HiTraceFlag class, HiTraceTracePointType class and HiTraceCommunicationMode class
    InitNapiClass(env, exports);
    return exports;
}
EXTERN_C_END

static napi_module hitrace_module = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = TraceNapiInit,
    .nm_modname = "hitrace",
    .nm_priv = ((void *)0),
    .reserved = {0}
};

extern "C" __attribute__((constructor)) void RegisterModule(void)
{
    napi_module_register(&hitrace_module);
}