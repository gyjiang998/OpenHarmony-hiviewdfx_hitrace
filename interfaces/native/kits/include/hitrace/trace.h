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

#ifndef HITRACE_METER_NDK_H
#define HITRACE_METER_NDK_H
/**
 * @addtogroup Hitrace
 * @{
 *
 * @brief In the OpenHarmony, HiTrace provides developers with maintenance and test interfaces for service process call chain tracing.
 *
 * @syscap SystemCapability.HiviewDFX.HiLog
 *
 * @since 10
 */

/**
 * @file hitrace_meter_ndk.h
 *
 * @brief Defines the dotting functions of the Hitrace module.
 *
 * This module traces process tracks and measures program execution performance, Enter a task name or task ID to start dotting.
 *
 * Sample code:\n
 * Defining the service domain:\n
 *     #include <hitrace/hitrace_meter_ndk.h>\n
 * Outputting logs:\n
 *     OH_HiTrace_StartTrace(name);\n
 *     OH_HiTrace_FinishTrace();\n
 * Output result:\n
 *     state_change_ha-875     (    622) [000] ....    53.498890: tracing_mark_write: B|622|H:virtual bool OHOS::AppExecFwk::BundleMgrProxy::GetBundleNameForUid(const int, std::string &)\n
 *     state_change_ha-875     (    622) [000] ....    53.501302: tracing_mark_write: E|622|\n
 * @since 10
 */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief start a task.
 *
 * Marks the start of a pre-trace time-consuming task. By default, dotting tasks with the same name are executed in serial mode.
 *
 * @param name task name, you can trace the entire call chain based on the task name.
 * @since 10
 */
void OH_HiTrace_StartTrace(const char* name);

/**
 * @brief finish a task.
 *
 * This command is used to mark the end of a time-consuming pre-trace task.
 * The name of finishTrace must be the same as those of startTrace at the start of the flow.
 * @since 10
 */
void OH_HiTrace_FinishTrace();

/**
 * @brief start a async task.
 *
 * If multiple tasks with the same name need to be traced or the same task needs to be traced for multiple times 
 * and the tasks are executed at the same time, the task ID of the startTrace interface is different each time.
 * If the tasks with the same name are executed in serial mode, the task IDs can be the same.
 * @since 10
 */
void OH_HiTrace_StartAsyncTrace(const char* name, int32_t taskId);

/**
 * @brief finish a async task.
 *
 * If multiple tasks with the same name need to be traced or the same task needs to be traced for multiple times 
 * and the tasks are executed at the same time, the task ID of the startTrace interface is different each time.
 * If the tasks with the same name are executed in serial mode, the task IDs can be the same.
 * The name and taskId of finishTrace must be the same as those of startTrace at the start of the flow.
 * @since 10
 */
void OH_HiTrace_FinishAsyncTrace(const char* name, int32_t taskId);

/**
 * @brief count trace.
 * 
 * Calculate the total number of tasks with the same task name.
 * @since 10
 */
void OH_HiTrace_CountTrace(const char* name, int64_t count);

#ifdef __cplusplus
}
#endif
#endif // HITRACE_METER_NDK_H