/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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

#include "trace_dump_executor.h"

#include <algorithm>
#include <securec.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

#include "common_define.h"
#include "common_utils.h"
#include "file_ageing_utils.h"
#include "hilog/log.h"
#include "trace_file_utils.h"
#include "trace_json_parser.h"

namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
#ifdef LOG_DOMAIN
#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002D33
#endif
#ifdef LOG_TAG
#undef LOG_TAG
#define LOG_TAG "HitraceDumpExecutor"
#endif
namespace {
constexpr int BYTE_PER_KB = 1024;
constexpr int MAX_NEW_TRACE_FILE_LIMIT = 5;
#ifdef HITRACE_UNITTEST
constexpr int DEFAULT_CACHE_FILE_SIZE = 15 * 1024;
#else
constexpr int DEFAULT_CACHE_FILE_SIZE = 150 * 1024;
#endif
constexpr uint64_t SYNC_RETURN_TIMEOUT_NS = 5000000000; // 5s
constexpr int64_t ASYNC_DUMP_FILE_SIZE_ADDITION = 1024 * 1024; // 1MB

static bool g_isRootVer = IsRootVersion();

uint64_t g_sliceMaxDuration = 30; // 30 : 30 seconds as default cache trace slice duration

// use for control status of trace dump loop.
std::atomic<bool> g_isDumpRunning(false);
std::atomic<bool> g_isDumpEnded(true);
std::atomic<bool> g_interruptCache(false);
std::atomic<bool> g_readFlag(true);
std::atomic<bool> g_writeFlag(true);

std::vector<std::string> FilterLoopTraceResult(const std::vector<TraceFileInfo>& looptraceFiles)
{
    std::vector<std::string> outputFiles = {};
    for (const auto& output : looptraceFiles) {
        if (output.isNewFile) {
            outputFiles.emplace_back(output.filename);
        }
    }
    return outputFiles;
}

bool IsGenerateNewFile(std::shared_ptr<ITraceSource> traceSource, const TraceDumpType traceType, int& count)
{
    if (access(traceSource->GetTraceFilePath().c_str(), F_OK) == 0) {
        return false;
    }
    if (count > MAX_NEW_TRACE_FILE_LIMIT) {
        HILOG_ERROR(LOG_CORE, "create new trace file limited.");
        return false;
    }
    count++;
    auto newFileName = GenerateTraceFileName(traceType);
    traceSource->UpdateTraceFile(newFileName);
    HILOG_INFO(LOG_CORE, "IsGenerateNewFile: update tracesource filename : %{public}s", newFileName.c_str());
    return true;
}

void PreTraceContentDump(const TraceContentPtr& traceContentPtr)
{
    traceContentPtr.fileHdr->ResetCurrentFileSize();
    if (!traceContentPtr.fileHdr->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "fileHdr WriteTraceContent failed.");
    }
    if (!traceContentPtr.baseInfo->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "baseInfo WriteTraceContent failed.");
    }
    if (!traceContentPtr.eventFmt->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "fileHdr WriteTraceContent failed.");
    }
}

void AfterTraceContentDump(const TraceContentPtr& traceContentPtr)
{
    if (!traceContentPtr.cmdLines->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "cmdLines WriteTraceContent failed.");
    }
    if (!traceContentPtr.tgids->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "tgids WriteTraceContent failed.");
    }
    if (!traceContentPtr.headerPage->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "headerPage WriteTraceContent failed.");
    }
    if (!traceContentPtr.printkFmt->WriteTraceContent()) {
        HILOG_INFO(LOG_CORE, "printkFmt WriteTraceContent failed.");
    }
}
}

bool ITraceDumpStrategy::CreateTraceContentPtr(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request, TraceContentPtr& contentPtr)
{
    contentPtr.fileHdr = traceSource->GetTraceFileHeader();
    if (contentPtr.fileHdr == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceFileHeader failed.");
        return false;
    }
    contentPtr.baseInfo = traceSource->GetTraceBaseInfo();
    if (contentPtr.baseInfo == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceBaseInfo failed.");
        return false;
    }
    contentPtr.eventFmt = traceSource->GetTraceEventFmt();
    if (contentPtr.eventFmt == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceEventFmt failed.");
        return false;
    }
    contentPtr.cpuRaw = traceSource->GetTraceCpuRaw(request);
    if (contentPtr.cpuRaw == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceCpuRaw failed.");
        return false;
    }
    contentPtr.cmdLines = traceSource->GetTraceCmdLines();
    if (contentPtr.cmdLines == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceCmdLines failed.");
        return false;
    }
    contentPtr.tgids = traceSource->GetTraceTgids();
    if (contentPtr.tgids == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceTgids failed.");
        return false;
    }
    contentPtr.headerPage = traceSource->GetTraceHeaderPage();
    if (contentPtr.headerPage == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTraceHeaderPage failed.");
        return false;
    }
    contentPtr.printkFmt = traceSource->GetTracePrintkFmt();
    if (contentPtr.printkFmt == nullptr) {
        HILOG_ERROR(LOG_CORE, "CreateTraceContentPtr: GetTracePrintkFmt failed.");
        return false;
    }
    return true;
}

TraceDumpRet SnapshotTraceDumpStrategy::Execute(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request)
{
    struct TraceContentPtr traceContentPtr;
    if (!CreateTraceContentPtr(traceSource, request, traceContentPtr)) {
        HILOG_ERROR(LOG_CORE, "SnapshotTraceDumpStrategy: CreateTraceContentPtr failed.");
        return {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0, 0};
    }
    PreTraceContentDump(traceContentPtr);
    if (!traceContentPtr.cpuRaw->WriteTraceContent()) {
        return {traceContentPtr.cpuRaw->GetDumpStatus(), "", 0, 0, 0};
    }
    AfterTraceContentDump(traceContentPtr);

    auto traceFile = traceContentPtr.cpuRaw->GetTraceFilePath();
    TraceDumpRet ret = {
        .code = traceContentPtr.cpuRaw->GetDumpStatus(),
        .traceStartTime = traceContentPtr.cpuRaw->GetFirstPageTimeStamp(),
        .traceEndTime = traceContentPtr.cpuRaw->GetLastPageTimeStamp(),
    };
    if (strncpy_s(ret.outputFile, TRACE_FILE_LEN, traceFile.c_str(), TRACE_FILE_LEN - 1) != 0) {
        HILOG_ERROR(LOG_CORE, "SnapshotTraceDumpStrategy: strncpy_s failed.");
    }

    return ret;
}

bool RecordTraceDumpStrategy::ProcessTraceContent(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request, TraceContentPtr& traceContentPtr, TraceProcessResult& result)
{
    while (g_isDumpRunning.load()) {
        sleep(1);
        auto updatedRequest = request;
        updatedRequest.traceEndTime = GetCurBootTime();
        traceContentPtr.cpuRaw = traceSource->GetTraceCpuRaw(updatedRequest);
        if (!traceContentPtr.cpuRaw->WriteTraceContent()) {
            result = {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0};
            return false;
        }
        result.code = traceContentPtr.cpuRaw->GetDumpStatus();
        result.traceFile = traceContentPtr.cpuRaw->GetTraceFilePath();
        result.traceStartTime = traceContentPtr.cpuRaw->GetFirstPageTimeStamp();
        result.traceEndTime = traceContentPtr.cpuRaw->GetLastPageTimeStamp();
        if (traceContentPtr.cpuRaw->IsOverFlow()) {
            HILOG_INFO(LOG_CORE, "RecordTraceDumpStrategy: write trace content overflow.");
            break;
        }
    }
    return true;
}

TraceDumpRet RecordTraceDumpStrategy::Execute(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request)
{
    int newFileCount = 1;
    TraceProcessResult result = {};
    do {
        struct TraceContentPtr traceContentPtr;
        if (!CreateTraceContentPtr(traceSource, request, traceContentPtr)) {
            HILOG_ERROR(LOG_CORE, "RecordTraceDumpStrategy: CreateTraceContentPtr failed.");
            return {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0, 0};
        }
        PreTraceContentDump(traceContentPtr);
        if (!ProcessTraceContent(traceSource, request, traceContentPtr, result)) {
            if (!IsGenerateNewFile(traceSource, TraceDumpType::TRACE_RECORDING, newFileCount)) {
                HILOG_ERROR(LOG_CORE, "RecordTraceDumpStrategy: write raw trace content failed.");
                break;
            }
            continue;
        }
        AfterTraceContentDump(traceContentPtr);
    } while (IsGenerateNewFile(traceSource, TraceDumpType::TRACE_RECORDING, newFileCount));

    TraceDumpRet ret = {
        .code = result.code,
        .traceStartTime = result.traceStartTime,
        .traceEndTime = result.traceEndTime,
    };
    if (strncpy_s(ret.outputFile, TRACE_FILE_LEN, result.traceFile.c_str(), TRACE_FILE_LEN - 1) != 0) {
        HILOG_ERROR(LOG_CORE, "RecordTraceDumpStrategy: strncpy_s failed.");
    }
    return ret;
}

bool CacheTraceDumpStrategy::ProcessTraceContent(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request, TraceContentPtr& traceContentPtr, TraceProcessResult& result,
    uint64_t& sliceDuration)
{
    while (g_isDumpRunning.load()) {
        struct timespec bts = {0, 0};
        clock_gettime(CLOCK_BOOTTIME, &bts);
        uint64_t startTime = static_cast<uint64_t>(bts.tv_sec * S_TO_NS + bts.tv_nsec);
        sleep(1);
        if (!traceContentPtr.cpuRaw->WriteTraceContent()) {
            result = {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0};
            return false;
        }
        clock_gettime(CLOCK_BOOTTIME, &bts);
        uint64_t endTime = static_cast<uint64_t>(bts.tv_sec * S_TO_NS + bts.tv_nsec);
        uint64_t timeDiff = (endTime - startTime) / S_TO_NS;
        result.code = traceContentPtr.cpuRaw->GetDumpStatus();
        result.traceFile = traceContentPtr.cpuRaw->GetTraceFilePath();
        result.traceStartTime = traceContentPtr.cpuRaw->GetFirstPageTimeStamp();
        result.traceEndTime = traceContentPtr.cpuRaw->GetLastPageTimeStamp();
        sliceDuration += timeDiff;
        if (sliceDuration >= g_sliceMaxDuration || g_interruptCache.load()) {
            sliceDuration = 0;
            break;
        }
    }
    return true;
}

TraceDumpRet CacheTraceDumpStrategy::Execute(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request)
{
    int newFileCount = 1;
    TraceProcessResult result;
    uint64_t sliceDuration = 0;
    do {
        struct TraceContentPtr traceContentPtr;
        if (!CreateTraceContentPtr(traceSource, request, traceContentPtr)) {
            return {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0, 0};
        }
        PreTraceContentDump(traceContentPtr);
        if (!ProcessTraceContent(traceSource, request, traceContentPtr, result, sliceDuration)) {
            if (!IsGenerateNewFile(traceSource, TraceDumpType::TRACE_CACHE, newFileCount)) {
                HILOG_ERROR(LOG_CORE, "CacheTraceDumpStrategy: write raw trace content failed.");
                break;
            }
            continue;
        }
        AfterTraceContentDump(traceContentPtr);
    } while (IsGenerateNewFile(traceSource, TraceDumpType::TRACE_CACHE, newFileCount));

    TraceDumpRet ret = {
        .code = result.code,
        .traceStartTime = result.traceStartTime,
        .traceEndTime = result.traceEndTime,
    };
    if (strncpy_s(ret.outputFile, TRACE_FILE_LEN, result.traceFile.c_str(), TRACE_FILE_LEN - 1) != 0) {
        HILOG_ERROR(LOG_CORE, "CacheTraceDumpStrategy: strncpy_s failed.");
    }
    return ret;
}

TraceDumpExecutor::TraceDumpExecutor()
{
    if (!IsTraceMounted(tracefsDir_)) {
        HILOG_ERROR(LOG_CORE, "TraceDumpExecutor: Trace is not mounted.");
    }
}

bool TraceDumpExecutor::PreCheckDumpTraceLoopStatus()
{
    if (!g_isDumpEnded.load()) {
        return false;
    }
    g_isDumpRunning.store(true);
    g_isDumpEnded.store(false);
    return true;
}

bool TraceDumpExecutor::StartDumpTraceLoop(const TraceDumpParam& param)
{
    {
        std::lock_guard<std::mutex> lck(traceFileMutex_);
        loopTraceFiles_.clear();
        GetTraceFilesInDir(loopTraceFiles_, TraceDumpType::TRACE_RECORDING);
        FileAgeingUtils::HandleAgeing(loopTraceFiles_, TraceDumpType::TRACE_RECORDING);
    }

    if (param.fileSize == 0 && g_isRootVer) {
        std::string traceFile = param.outputFile.empty() ? GenerateTraceFileName(param.type) : param.outputFile;
        if (DoDumpTraceLoop(param, traceFile, false)) {
            std::lock_guard<std::mutex> lck(traceFileMutex_);
            loopTraceFiles_.emplace_back(traceFile);
        }
        g_isDumpEnded.store(true);
        g_isDumpRunning.store(false);
        return true;
    }

    while (g_isDumpRunning.load()) {
        FileAgeingUtils::HandleAgeing(loopTraceFiles_, param.type);
        std::string traceFile = GenerateTraceFileName(param.type);
        if (DoDumpTraceLoop(param, traceFile, true)) {
            std::lock_guard<std::mutex> lck(traceFileMutex_);
            loopTraceFiles_.emplace_back(traceFile);
        } else {
            break;
        }
    }
    g_isDumpEnded.store(true);
    g_isDumpRunning.store(false);
    return true;
}

std::vector<std::string> TraceDumpExecutor::StopDumpTraceLoop()
{
    g_isDumpRunning.store(false);
    while (!g_isDumpEnded.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100)); // 100 : 100ms
        g_isDumpRunning.store(false);
    }

    std::lock_guard<std::mutex> lck(traceFileMutex_);
    return FilterLoopTraceResult(loopTraceFiles_);
}

bool TraceDumpExecutor::StartCacheTraceLoop(const TraceDumpParam& param,
    uint64_t totalFileSize, uint64_t sliceMaxDuration)
{
    g_sliceMaxDuration = sliceMaxDuration;
    while (g_isDumpRunning.load()) {
        auto traceFile = GenerateTraceFileName(param.type);
        if (DoDumpTraceLoop(param, traceFile, true)) {
            std::lock_guard<std::mutex> cacheLock(traceFileMutex_);
            ClearCacheTraceFileBySize(cacheTraceFiles_, totalFileSize);
            HILOG_INFO(LOG_CORE, "ProcessCacheTask: save cache file.");
        } else {
            break;
        }
    }
    g_isDumpEnded.store(true);
    return true;
}

void TraceDumpExecutor::StopCacheTraceLoop()
{
    g_isDumpRunning.store(false);
    while (!g_isDumpEnded.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100)); // 100 : 100ms
        g_isDumpRunning.store(false);
    }
}

TraceDumpRet TraceDumpExecutor::DumpTrace(const TraceDumpParam& param)
{
    MarkClockSync(tracefsDir_);
    constexpr int waitTime = 10000; // 10ms
    usleep(waitTime);
    const std::string traceFile = GenerateTraceFileName(param.type);
    return DumpTraceInner(param, traceFile);
}

std::vector<TraceFileInfo> TraceDumpExecutor::GetCacheTraceFiles()
{
    g_interruptCache.store(true);
    std::vector<TraceFileInfo> cacheFiles;
    {
        std::lock_guard<std::mutex> lock(traceFileMutex_);
        cacheFiles = cacheTraceFiles_;
        g_interruptCache.store(false);
    }
    return cacheFiles;
}

#ifdef HITRACE_UNITTEST
void TraceDumpExecutor::ClearCacheTraceFiles()
{
    std::lock_guard<std::mutex> lck(traceFileMutex_);
    cacheTraceFiles_.clear();
}

void TraceDumpExecutor::InitDumpTraceLoopStatus()
{
    g_isDumpRunning.store(false);
    g_isDumpEnded.store(true);
}
#endif

void TraceDumpExecutor::SetTraceDumpStrategy(std::unique_ptr<ITraceDumpStrategy> strategy)
{
    dumpStrategy_ = std::move(strategy);
}

TraceDumpRet TraceDumpExecutor::ExecuteDumpTrace(std::shared_ptr<ITraceSource> traceSource,
    const TraceDumpRequest& request)
{
    if (dumpStrategy_ == nullptr) {
        HILOG_ERROR(LOG_CORE, "ExecuteDumpTrace : No write strategy set!");
        return { TraceErrorCode::FILE_ERROR, "", 0, 0 }; // todo
    }
    return dumpStrategy_->Execute(traceSource, request);
}

bool TraceDumpExecutor::DoDumpTraceLoop(const TraceDumpParam& param, std::string& traceFile, bool isLimited)
{
    if (tracefsDir_.empty()) {
        HILOG_ERROR(LOG_CORE, "DumpTrace : Trace fs path is empty.");
        return false;
    }
    MarkClockSync(tracefsDir_);
    int fileSizeThreshold = param.type == TraceDumpType::TRACE_CACHE ?
        DEFAULT_CACHE_FILE_SIZE * BYTE_PER_KB : DEFAULT_FILE_SIZE * BYTE_PER_KB;
    if (param.fileSize != 0) {
        fileSizeThreshold = param.fileSize * BYTE_PER_KB;
    }
    std::shared_ptr<ITraceSource> traceSource = nullptr;
    if (IsHmKernel()) {
        traceSource = std::make_shared<TraceSourceHM>(tracefsDir_, traceFile);
    } else {
        traceSource = std::make_shared<TraceSourceLinux>(tracefsDir_, traceFile);
    }
    if (param.type == TraceDumpType::TRACE_RECORDING) {
        SetTraceDumpStrategy(std::make_unique<RecordTraceDumpStrategy>());
    } else {
        SetTraceDumpStrategy(std::make_unique<CacheTraceDumpStrategy>());
    }

    TraceDumpRequest request = { param.type, fileSizeThreshold, isLimited, param.traceStartTime, param.traceEndTime };

    std::lock_guard<std::mutex> lck(traceFileMutex_);
    auto dumpRet = ExecuteDumpTrace(traceSource, request);
    HILOG_INFO(LOG_CORE, "DoDumpTraceLoop: ExecuteDumpTrace done, errorcode: %{public}d, tracefile: %{public}s",
        static_cast<uint8_t>(dumpRet.code), dumpRet.outputFile);
    if (dumpRet.code != TraceErrorCode::SUCCESS) {
        HILOG_ERROR(LOG_CORE, "DoDumpTraceLoop : Execute loop trace dump failed.");
        return false;
    }
    traceFile = traceSource->GetTraceFilePath();
    if (param.type == TraceDumpType::TRACE_CACHE) {
        TraceFileInfo traceFileInfo;
        if (!SetFileInfo(true, traceFile, dumpRet.traceStartTime, dumpRet.traceEndTime, traceFileInfo)) {
            RemoveFile(traceFile);
            return false;
        }
        traceFile = traceFileInfo.filename;
        cacheTraceFiles_.emplace_back(traceFileInfo);
    }
    if (access(traceFile.c_str(), F_OK) == -1) {
        HILOG_ERROR(LOG_CORE, "DoDumpTraceLoop : Trace file (%{public}s) not found.", traceFile.c_str());
        return false;
    }
    return true;
}

TraceDumpRet TraceDumpExecutor::DumpTraceInner(const TraceDumpParam& param, const std::string& traceFile)
{
    std::shared_ptr<ITraceSource> traceSource = nullptr;
    if (tracefsDir_.empty()) {
        HILOG_ERROR(LOG_CORE, "DumpTrace : Trace fs path is empty.");
        return { TraceErrorCode::TRACE_NOT_SUPPORTED, "", 0, 0 }; // todo
    }
    if (IsHmKernel()) {
        traceSource = std::make_shared<TraceSourceHM>(tracefsDir_, traceFile);
    } else {
        traceSource = std::make_shared<TraceSourceLinux>(tracefsDir_, traceFile);
    }

    TraceDumpRequest request = {
        param.type,
        0,
        false,
        param.traceStartTime,
        param.traceEndTime
    };

    SetTraceDumpStrategy(std::make_unique<SnapshotTraceDumpStrategy>());
    return ExecuteDumpTrace(traceSource, request);
}
} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS