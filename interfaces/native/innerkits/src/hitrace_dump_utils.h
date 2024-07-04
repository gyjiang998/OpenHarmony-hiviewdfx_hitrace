/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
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

#ifndef HITRACE_DUMP_UTILS_H
#define HITRACE_DUMP_UTILS_H

#include <map>
#include <string>
#include <vector>

#include "common_utils.h"

namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
constexpr uint8_t HM_FILE_RAW_TRACE = 1;
constexpr int ALIGNMENT_COEFFICIENT = 4;
constexpr uint16_t MAGIC_NUMBER = 57161;
constexpr uint16_t VERSION_NUMBER = 1;
constexpr uint8_t FILE_RAW_TRACE = 0;

const std::string DEFAULT_OUTPUT_DIR = "/data/log/hitrace/";

#ifndef PAGE_SIZE
constexpr size_t PAGE_SIZE = 4096;
#endif

struct TraceParams {
    std::vector<std::string> tags;
    std::vector<std::string> tagGroups;
    std::string bufferSize;
    std::string clockType;
    std::string isOverWrite;
    std::string outputFile;
    std::string fileSize;
    std::string fileLimit;
    std::string appPid;
};

struct alignas(ALIGNMENT_COEFFICIENT) TraceFileHeader {
    uint16_t magicNumber {MAGIC_NUMBER};
    uint8_t fileType {FILE_RAW_TRACE};
    uint16_t versionNumber {VERSION_NUMBER};
    uint32_t reserved {0};
};

static WriteEventFile(std::string &srcPath, int outFd);

static void SetClock(const std::string& traceRootPath, const std::string& clockType);

static std::string ReadFile(const std::string& filename);

static bool SetProperty(const std::string& property, const std::string& value);

static void SetTraceNodeStatus(const std::string &nodePath, bool enabled);

// Arch is 64bit when reserved = 0; Arch is 32bit when reserved = 1.
static void GetArchWordSize(TraceFileHeader& header);

static int GetCpuProcessors();

static void GetCpuNums(TraceFileHeader& header);

static bool CheckTags(const std::vector<std::string> &tags, const std::map<std::string, TagCategory> &allTags);

static bool CheckTagGroup(const std::vector<std::string> &tagGroups,
                          const std::map<std::string, std::vector<std::string>> &tagGroupTable);

static bool WriteStrToFile(const std::string& filename, const std::string& str);

static bool CheckPage(uint8_t contentType, uint8_t *page);

static std::string GenerateName(bool isSnapshot = true);

/**
 * When the raw trace is started, clear the saved_events_format files in the folder.
 */
static void ClearSavedEventsFormat();

static void GetFilesInDirectory(std::vector<std::string> &fileNames);

/**
 * open trace file aging mechanism
 */
static void ClearOldTraceFileInDirectory(const TraceParams& traceParams);

static bool ReadRawTrace(std::string &outputFileName);

static bool WaitPidTimeout(pid_t pid, const int timeoutUsec);

static void SetProcessName(std::string& processName);

static uint64_t GetSysParamTags();

static bool ParseArgs(const std::string &args, TraceParams &cmdTraceParams,
                      const std::map<std::string, TagCategory> &allTags,
                      const std::map<std::string, std::vector<std::string>> &tagGroupTable);

static void ClearRemainingTrace();

} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS


#endif // HITRACE_DUMP_UTILS_H