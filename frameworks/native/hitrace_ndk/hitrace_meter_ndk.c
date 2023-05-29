/*
 * Copyright (c) 2021-2022 Huawei Device Co., Ltd.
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

#include "hitrace/trace.h"
#include "hitrace_meter_wrapper.h"

void OH_HiTrace_StartTrace(const char* value)
{
    StartTraceCwrapper(value);
}

void OH_HiTrace_FinishTrace()
{
    FinishTraceCwrapper();
}

void OH_HiTrace_StartAsyncTrace(const char* value, int32_t taskId)
{
    StartAsyncTraceCwrapper(value, taskId);
}

void OH_HiTrace_FinisAsynchTrace(const char* value, int32_t taskId)
{
    FinishAsyncTraceCwrapper(value, taskId);
}

void OH_HiTrace_CountTrace(const char* value, int64_t count)
{
    CountTraceCwrapper(value, count);
}