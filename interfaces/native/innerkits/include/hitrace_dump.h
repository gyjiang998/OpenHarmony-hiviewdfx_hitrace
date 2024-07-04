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

#ifndef HITRACE_DUMP_H
#define HITRACE_DUMP_H

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "hitrace_dump_utils.h"
#include "nocopyable.h"

namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
enum TraceErrorCode : uint8_t {
    SUCCESS = 0,
    TRACE_NOT_SUPPORTED = 1,
    TRACE_IS_OCCUPIED = 2,
    TAG_ERROR = 3,
    FILE_ERROR = 4,
    WRITE_TRACE_INFO_ERROR = 5,
    CALL_ERROR = 6,
};

enum TraceMode : uint8_t {
    CLOSE = 0,
    CMD_MODE = 1,
    SERVICE_MODE = 2,
    RECORDING_MODE = CMD_MODE,
    SNAPSHOT_MODE = SERVICE_MODE,
};

struct TraceRetInfo {
    TraceErrorCode errorCode;
    std::vector<std::string> outputFiles;
};

class TraceDumper final {
public:
    static TraceDumper &GetInstance();
    ~TraceDumper() = default;

    /**
     * Get the current trace mode.
    */
    TraceMode GetTraceMode();

    /**
     * Set trace parameters based on args for CMD_MODE.
    */
    TraceErrorCode OpenTrace(const std::string &args);

    /**
     * Set trace tags based on tagGroups for SERVICE_MODE.
    */
    TraceErrorCode OpenTrace(const std::vector<std::string> &tagGroups);

    /**
     * Reading trace data once from ftrace ringbuffer in the kernel.
     * Using child processes to process trace tasks.
    */
    TraceRetInfo DumpTrace();

    /**
     * Reading trace data once from ftrace ringbuffer in the kernel.
     * Using child processes to process trace tasks.
     * timeLimit: the maximum time(s) allowed for the trace task.
    */
    TraceRetInfo DumpTrace(int timeLimit);

    /**
     * Enable sub threads to periodically drop disk trace data.
     * End the periodic disk drop task until the next call to DumpTraceOff().
    */
    TraceErrorCode DumpTraceOn();

    /**
     * End the periodic disk drop task.
    */
    TraceRetInfo DumpTraceOff();

    /**
     * Turn off trace mode.
    */
    TraceErrorCode CloseTrace();

    /**
     * Get g_traceFilesTable.
    */
    std::vector<std::pair<std::string, int>> GetTraceFilesTable();

    /**
     * Set g_traceFilesTable.
    */
    void SetTraceFilesTable(std::vector<std::pair<std::string, int>>& traceFilesTable);

#ifdef HITRACE_UNITTEST
    void SetSysInitParamTags(uint64_t sysInitParamTags);
    bool SetCheckParam();
#endif

private:
    TraceDumper();
    DISALLOW_COPY_AND_ASSIGN(TraceDumper);

    std::string GetTraceFilePath(const std::string& filename);
    bool IsTraceMounted();
    void TraceShutDown(const std::map<std::string, TagCategory> &allTags);
    void TruncateTraceFile();
    bool ResetTracingConfig(const TraceParams &traceParams, const std::map<std::string, TagCategory> &allTags,
                            const std::map<std::string, std::vector<std::string>> &tagGroupTable);
    void EnableTraceTags(const TraceParams &traceParams, const std::map<std::string, TagCategory> &allTags,
                         const std::map<std::string, std::vector<std::string>> &tagGroupTable);


    TraceErrorCode HandleTraceOpenLocked(const TraceParams &traceParams,
                                         const std::map<std::string, TagCategory> &allTags,
                                         const std::map<std::string, std::vector<std::string>> &tagGroupTable)
    TraceErrorCode HandleServiceTraceOpenLocked(const std::vector<std::string> &tagGroups,
                                                const std::map<std::string, TagCategory> &allTags,
                                                const std::map<std::string, std::vector<std::string>> &tagGroupTable);

    TraceErrorCode DumpTraceInnerLocked(std::vector<std::string> &outputFiles);
    void ClearOldTraceFileLocked();
    void SearchFromTable(std::vector<std::string> &outputFiles, int nowSec);
    bool GenerateNewFile(int &outFd, std::string &outPath);

    bool CheckFileExist(const std::string &outputFile);
    bool CheckParam();
    bool CheckTraceFile();
    bool CheckServiceRunning();

    void RestartService();
    bool DumpTraceLoop(const std::string &outputFileName, bool isLimited);
    void ProcessDumpTask();
    void MonitorServiceTask();

    bool WriteFile(uint8_t contentType, const std::string &src, int outFd, const std::string &outputFile);
    bool WriteEventsFormat(const std::string& traceRootPath, int outFd, const std::string &outputFile);
    bool WriteHeaderPage(int outFd, const std::string &outputFile);
    bool WritePrintkFormats(int outFd, const std::string &outputFile);
    bool WriteKallsyms(int outFd);
    bool HmWriteCpuRawInner(int outFd, const std::string &outputFile);
    bool WriteCpuRawInner(int outFd, const std::string &outputFile);
    bool WriteCpuRaw(int outFd, const std::string &outputFile);
    bool WriteCmdlines(int outFd, const std::string &outputFile);
    bool WriteTgids(int outFd, const std::string &outputFile)

private:
    std::atomic<bool> dumpFlag_ = false;
    std::atomic<bool> dumpEnd_ = true;
    std::atomic<bool> serviceThreadIsStart_ = false;
    std::mutex traceMutex_;
    TraceMode traceMode_ = TraceMode::CLOSE; // protected by g_traceMutex
    uint64_t sysInitParamTags_ = 0;
    std::string traceRootPath_ = "";
    std::vector<std::pair<std::string, int>> traceFilesTable_;
    std::vector<std::string> outputFilesForCmd_;
    int outputFileSize_ = 0;
    int timeLimit_ = 0;
    int newTraceFileLimit_ = 0;
    int writeFileLimit_ = 0;
    bool needGenerateNewTraceFile_ = false;
    TraceParams currentTraceParams_ = {};
}
} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS
#endif // HITRACE_DUMP_H
