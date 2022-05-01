/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#include "hitrace/hitracec.h"

#include <hilog/log.h>

#include "hitrace_inner.h"

#undef LOG_DOMAIN
#undef LOG_TAG
static const unsigned int LOG_DOMAIN = 0xD002D03;
static const char* LOG_TAG = "HiTraceC";

HiTraceIdStruct HiTraceGetId()
{
    HiTraceIdStruct s = {};
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
    return s;
}

void HiTraceSetId(const HiTraceIdStruct* pId)
{
    (void)pId;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

void HiTraceClearId()
{
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

HiTraceIdStruct HiTraceBegin(const char* name, int flags)
{
    (void)name;
    (void)flags;
    HiTraceIdStruct s = {};
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
    return s;
}

void HiTraceEnd(const HiTraceIdStruct* pId)
{
    (void)pId;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

HiTraceIdStruct HiTraceCreateSpan()
{
    HiTraceIdStruct s = {};
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
    return s;
}

void HiTraceTracepointInner(HiTraceCommunicationMode mode, HiTraceTracepointType type, const HiTraceIdStruct* pId,
    const char* fmt, va_list args)
{
    (void)mode;
    (void)type;
    (void)pId;
    (void)fmt;
    (void)args;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

void HiTraceTracepointWithArgs(HiTraceTracepointType type, const HiTraceIdStruct* pId, const char* fmt, va_list args)
{
    (void)type;
    (void)pId;
    (void)fmt;
    (void)args;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

void HiTraceTracepointExWithArgs(HiTraceCommunicationMode mode, HiTraceTracepointType type, const HiTraceIdStruct* pId,
    const char* fmt, va_list args)
{
    (void)mode;
    (void)type;
    (void)pId;
    (void)fmt;
    (void)args;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

void HiTraceTracepoint(HiTraceTracepointType type, const HiTraceIdStruct* pId, const char* fmt, ...)
{
    (void)type;
    (void)pId;
    (void)fmt;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

void HiTraceTracepointEx(HiTraceCommunicationMode mode, HiTraceTracepointType type, const HiTraceIdStruct* pId,
    const char* fmt, ...)
{
    (void)mode;
    (void)type;
    (void)pId;
    (void)fmt;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
}

int HiTraceGetInfo(uint64_t* chainId, uint32_t* flags, uint64_t* spanId, uint64_t* parentSpanId)
{
    (void)chainId;
    (void)flags;
    (void)spanId;
    (void)parentSpanId;
    HILOG_WARN(LOG_CORE, "%{public}s not implement", __func__);
    return 0;
}
