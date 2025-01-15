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

#include "trace_file_utils.h"

#include <cinttypes>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <filesystem>
#include <stdio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <sys/types.h>
#include <securec.h>
#include <unistd.h>

#include "common_define.h"
#include "common_utils.h"
#include "hilog/log.h"

namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
#ifdef LOG_DOMAIN
#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002D33
#endif
#ifdef LOG_TAG
#undef LOG_TAG
#define LOG_TAG "HitraceUtils"
#endif
namespace {
const std::string TRACE_SNAPSHOT_PREFIX = "trace_";
const std::string TRACE_RECORDING_PREFIX = "record_trace_";
const std::string TRACE_CACHE_PREFIX = "cache_trace_";
const size_t DEFAULT_TRACE_FILE_LIMIT = 15;
const int TIME_BUFFER_SIZE = 16;
const int DEFAULT_TRACE_DURATION = 30;
constexpr uint64_t MS_TO_NS = 1000000;
constexpr uint64_t S_TO_NS = 1000000000;
}

std::map<TRACE_TYPE, std::string> tracePrefixMap = {
    {TRACE_SNAPSHOT, TRACE_SNAPSHOT_PREFIX},
    {TRACE_RECORDING, TRACE_RECORDING_PREFIX},
    {TRACE_CACHE, TRACE_CACHE_PREFIX},
};

bool RemoveFile(const std::string& fileName)
{
    bool result = false;
    int fd = open(fileName.c_str(), O_RDONLY | O_NONBLOCK);
    if (fd == -1) {
        HILOG_WARN(LOG_CORE, "RemoveFile :: open file failed: %{public}s", fileName.c_str());
        return result;
    }
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
        HILOG_WARN(LOG_CORE, "RemoveFile :: get file lock failed, skip remove: %{public}s", fileName.c_str());
        close(fd);
        return result;
    }
    if (remove(fileName.c_str()) == 0) {
        HILOG_INFO(LOG_CORE, "RemoveFile :: Delete %{public}s success.", fileName.c_str());
    } else {
        HILOG_WARN(LOG_CORE, "RemoveFile :: Delete %{public}s failed.", fileName.c_str());
        result = true;
    }
    flock(fd, LOCK_UN);
    close(fd);
    return result;
}

void GetTraceFilesInDir(std::vector<FileWithTime>& fileList, TRACE_TYPE traceType)
{
    struct stat fileStat;
    for (const auto &entry : std::filesystem::directory_iterator(TRACE_FILE_DEFAULT_DIR)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        std::string fileName = entry.path().filename().string();
        HILOG_INFO(LOG_CORE, "GetTraceFilesInDir fileName: %{public}s.", fileName.c_str());
        if (fileName.substr(0, tracePrefixMap[traceType].size()) == tracePrefixMap[traceType]) {
            HILOG_INFO(LOG_CORE, "GetTraceFilesInDir check fileName: %{public}s.", fileName.c_str());
            if (stat((TRACE_FILE_DEFAULT_DIR + fileName).c_str(), &fileStat) == 0) {
                HILOG_INFO(LOG_CORE, "GetTraceFilesInDir psuh fileName: %{public}s.", fileName.c_str());
                fileList.push_back({fileName, fileStat.st_ctime, static_cast<uint64_t>(fileStat.st_size)});
            }
        }
    }
    HILOG_INFO(LOG_CORE, "GetTraceFilesInDir fileList size: %{public}d.", fileList.size());
    std::sort(fileList.begin(), fileList.end(), [](const FileWithTime& a, const FileWithTime& b) {
        return a.ctime < b.ctime;
    });
}

std::string GenerateTraceFileName(TRACE_TYPE traceType)
{
    // eg: /data/log/hitrace/trace_localtime@boottime.sys
    std::string name = TRACE_FILE_DEFAULT_DIR;
    name += tracePrefixMap[traceType];
    // get localtime
    time_t currentTime = time(nullptr);
    struct tm timeInfo = {};
    char timeBuf[TIME_BUFFER_SIZE] = {0};
    if (localtime_r(&currentTime, &timeInfo) == nullptr) {
        HILOG_INFO(LOG_CORE, "GenerateTraceFileName: get loacl time failed");
        return "";
    }
    (void)strftime(timeBuf, TIME_BUFFER_SIZE, "%Y%m%d%H%M%S", &timeInfo);
    name += std::string(timeBuf);
    // get boottime
    struct timespec bts = {0, 0};
    clock_gettime(CLOCK_BOOTTIME, &bts);
    name += "@" + std::to_string(bts.tv_sec) + "-" + std::to_string(bts.tv_nsec) + ".sys";

    struct timespec mts = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &mts);
    HILOG_INFO(LOG_CORE, "output trace: %{public}s, boot_time(%{public}" PRId64 "), mono_time(%{public}" PRId64 ").",
        name.c_str(), static_cast<int64_t>(bts.tv_sec), static_cast<int64_t>(mts.tv_sec));
    return name;
}

/**
 * When the SERVICE_MODE is started, clear the remaining trace files in the folder.
*/
void DelSnapshotTraceFile(const bool isDeleteSavedFmt, const int& keepFileCount, std::vector<TraceFileInfo>& traceFileVec)
{
    if (isDeleteSavedFmt) {
        DelSavedEventsFormat();
    }
    int vecSize = static_cast<int>(traceFileVec.size());
    if (traceFileVec.empty() || vecSize <= keepFileCount) {
        HILOG_INFO(LOG_CORE, "DelSnapshotTraceFile: no trace file need to be deleted.");
        return;
    }

    std::sort(traceFileVec.begin(), traceFileVec.end(), [](const TraceFileInfo& a, const TraceFileInfo& b) {
        return a.traceStartTime < b.traceStartTime;
    });
    int deleteFileCnt = vecSize - keepFileCount;
    for (int i = 0; i < deleteFileCnt; i++) {
        auto it = traceFileVec.begin();
        if (!RemoveFile((*it).filename)) {
            HILOG_INFO(LOG_CORE, "DelSnapshotTraceFile: remove file %{public}s failed.", (*it).filename.c_str());
        }
        traceFileVec.erase(it);
    }
}

/**
 * open trace file aging mechanism
 */
void DelOldRecordTraceFile(const int& fileLimit)
{
    size_t traceFileLimit = DEFAULT_TRACE_FILE_LIMIT;
    if (fileLimit != 0) {
        traceFileLimit = static_cast<size_t>(fileLimit);
    }
    HILOG_INFO(LOG_CORE, "DelOldRecordTraceFile: activate aging mechanism with file limit %{public}zu", traceFileLimit);

    std::vector<FileWithTime> fileList;
    GetTraceFilesInDir(fileList, TRACE_RECORDING);

    if (fileList.size() <= traceFileLimit) {
        HILOG_INFO(LOG_CORE, "DelOldRecordTraceFile: no record trace file need be deleted.");
        return;
    }

    size_t deleteNum = fileList.size() - traceFileLimit;
    for (size_t i = 0; i < deleteNum; ++i) {
        if (remove((TRACE_FILE_DEFAULT_DIR + fileList[i].filename).c_str()) == 0) {
            HILOG_INFO(LOG_CORE, "DelOldRecordTraceFile: delete first: %{public}s success.",
                fileList[i].filename.c_str());
        } else {
            HILOG_ERROR(LOG_CORE, "DelOldRecordTraceFile: delete first: %{public}s failed, errno: %{public}d.",
                fileList[i].filename.c_str(), errno);
        }
    }
}

void ClearOldTraceFile(std::vector<std::string>& fileLists, const int& fileLimit)
{
    if (fileLists.size() == 0) {
        return;
    }

    size_t traceFileLimit = DEFAULT_TRACE_FILE_LIMIT;
    if (fileLimit != 0) {
        traceFileLimit = static_cast<size_t>(fileLimit);
    }
    HILOG_INFO(LOG_CORE, "ClearOldTraceFile: activate aging mechanism with file limit %{public}zu", traceFileLimit);

    if (fileLists.size() > traceFileLimit && access(fileLists[0].c_str(), F_OK) == 0) {
        if (remove(fileLists[0].c_str()) == 0) {
            fileLists.erase(fileLists.begin());
            HILOG_INFO(LOG_CORE, "ClearOldTraceFile: delete first success.");
        } else {
            HILOG_ERROR(LOG_CORE, "ClearOldTraceFile: delete first failed, errno: %{public}d.", errno);
        }
    }
}

/**
 * When the raw trace is started, clear the saved_events_format files in the folder.
 */
void DelSavedEventsFormat()
{
    const std::string savedEventsFormatPath = TRACE_FILE_DEFAULT_DIR + TRACE_SAVED_EVENTS_FORMAT;
    if (access(savedEventsFormatPath.c_str(), F_OK) != 0) {
        // saved_events_format not exit
        return;
    }
    // saved_events_format exit
    if (remove(savedEventsFormatPath.c_str()) == 0) {
        HILOG_INFO(LOG_CORE, "Delete saved_events_format success.");
    } else {
        HILOG_ERROR(LOG_CORE, "Delete saved_events_format failed.");
    }
}

void DelCacheTraceFile(std::vector<TraceFileInfo>& cacheFileVec)
{
    if (cacheFileVec.empty()) {
        HILOG_INFO(LOG_CORE, "DelCacheTraceFile: no cache file need to be deleted.");
        return;
    }
    std::sort(cacheFileVec.begin(), cacheFileVec.end(), [](const TraceFileInfo& a, const TraceFileInfo& b) {
        return a.traceStartTime < b.traceStartTime;
    });
    time_t currentTime;
    time(&currentTime);
    for (size_t i = 0; i < cacheFileVec.size(); ++i) {
        if (cacheFileVec[i].traceEndTime < static_cast<uint64_t>(currentTime - DEFAULT_TRACE_DURATION)) {
            if (remove(cacheFileVec[i].filename.c_str()) == 0) {
                HILOG_INFO(LOG_CORE, "DelCacheTraceFile: delete first: %{public}s success.",
                    cacheFileVec[i].filename.c_str());
            } else {
                HILOG_ERROR(LOG_CORE, "DelOldRecordTraceFile: delete first: %{public}s failed, errno: %{public}d.",
                    cacheFileVec[i].filename.c_str(), errno);
            }
            cacheFileVec.erase(cacheFileVec.begin());
        }
    }
}

void ClearCacheTraceFile(std::vector<TraceFileInfo>& cacheFileVec, const uint64_t& fileSizeLimit)
{
    if (cacheFileVec.empty()) {
        HILOG_INFO(LOG_CORE, "ClearCacheTraceFile: no cache file need to be deleted.");
        return;
    }
    std::sort(cacheFileVec.begin(), cacheFileVec.end(), [](const TraceFileInfo& a, const TraceFileInfo& b) {
        return a.traceStartTime < b.traceStartTime;
    });
    uint64_t totalCacheFileSize = 0;
    for (size_t i = 0; i < cacheFileVec.size(); ++i) {
        totalCacheFileSize += cacheFileVec[i].fileSize;
    }
    while (totalCacheFileSize > fileSizeLimit) {
        if (cacheFileVec.empty()) {
            HILOG_INFO(LOG_CORE, "ClearCacheTraceFile: cacheFileVec is empty.");
            return;
        }
        auto it = cacheFileVec.begin();
        if (remove((*it).filename.c_str()) == 0) {
            totalCacheFileSize = totalCacheFileSize - (*it).fileSize;
            HILOG_INFO(LOG_CORE, "ClearCacheTraceFile: delete first %{public}s success.", (*it).filename.c_str());
        } else {
            HILOG_ERROR(LOG_CORE, "ClearCacheTraceFile: delete first: %{public}s failed, errno: %{public}d",
                (*it).filename.c_str(), errno);
        }
        cacheFileVec.erase(it);
    }
}

bool GetFileSize(const std::string& filePath, uint64_t& fileSize)
{
    struct stat fileInfo;
    int ret = stat(filePath.c_str(), &fileInfo);
    if (ret != 0) {
        HILOG_ERROR(LOG_CORE, "%{public}s is not exist, ret is %{public}d.", filePath.c_str(), ret);
        return false;
    }
    fileSize += static_cast<uint64_t>(fileInfo.st_size);
    return true;
}

bool ConvertPageTraceTimeToUtTime(const uint64_t& pageTraceTime, time_t& utPageTraceTime)
{
    struct sysinfo info;
    if (sysinfo(&info) != 0) {
        HILOG_ERROR(LOG_CORE, "ConvertPageTraceTimeToUtTime: get sysinfo failed, errno: %{public}d", errno);
        return false;
    }
    uint64_t utNow = static_cast<uint64_t>(std::time(nullptr));
    uint64_t utBootTime = utNow - info.uptime;
    utPageTraceTime = static_cast<time_t>(utBootTime + pageTraceTime / S_TO_NS);
    return true;
}

std::string RegenerateTraceFileName(const std::string& fileName, const uint64_t& firstPageTraceTime, const uint64_t& traceDuration)
{
    char name[256] = {};
    uint32_t bootTime = 0;
    uint32_t duration = 0;
    if (sscanf_s(fileName.c_str(), "%[a-z/_]trace_%*[^@]@%u[^_]%u.sys",
        name, &bootTime, &duration) == -1) {
        return "";
    }
    time_t utFirstPageTraceTime;
    if (!ConvertPageTraceTimeToUtTime(firstPageTraceTime, utFirstPageTraceTime)) {
        HILOG_ERROR(LOG_CORE, "RegenerateTraceFileName: ConvertPageTraceTimeToUtTime failed. firstPageTraceTime:(%{public}" PRIu64 "), utFirstPageTraceTime:(%{public}" PRIu64 ").",
            firstPageTraceTime, static_cast<uint64_t>(utFirstPageTraceTime));
        return "";
    }
    HILOG_INFO(LOG_CORE, "firstPageTraceTime:(%{public}" PRIu64 "), utFirstPageTraceTime:(%{public}" PRIu64 ").",
            firstPageTraceTime, static_cast<uint64_t>(utFirstPageTraceTime));
    struct tm timeInfo = {};
    char timeBuf[TIME_BUFFER_SIZE] = {0};
    if (localtime_r(&utFirstPageTraceTime, &timeInfo) == nullptr) {
        HILOG_ERROR(LOG_CORE, "RegenerateTraceFileName: get loacl time failed");
        return "";
    }
    (void)strftime(timeBuf, TIME_BUFFER_SIZE, "%Y%m%d%H%M%S", &timeInfo);
    char newName[256] = {};
    sprintf(newName, "%strace_%s@%u-%u.sys", name, timeBuf, bootTime, duration);
    return std::string(newName);
}

bool RenameTraceFile(const std::string& fileName, std::string& newFileName, 
    const uint64_t& firstPageTraceTime, const uint64_t& lastPageTraceTime)
{
    if (firstPageTraceTime >= lastPageTraceTime) {
        HILOG_ERROR(LOG_CORE,
            "RenameTraceFile: firstPageTraceTime is larger than lastPageTraceTime, firstPageTraceTime:(%{public}" PRIu64 "), lastPageTraceTime:(%{public}" PRIu64 ")",
            firstPageTraceTime, lastPageTraceTime);
        return false;
    }
    uint64_t traceDuration = (lastPageTraceTime - firstPageTraceTime) / MS_TO_NS;
    HILOG_INFO(LOG_CORE, "RenameTraceFile: firstPageTraceTime:(%{public}" PRIu64 "), lastPageTraceTime:(%{public}" PRIu64 "), traceDuration:(%{public}" PRIu64 ").",
        firstPageTraceTime, lastPageTraceTime, traceDuration);
    newFileName = RegenerateTraceFileName(fileName, firstPageTraceTime, traceDuration).c_str();
    if (newFileName == "") {
        HILOG_ERROR(LOG_CORE, "RenameTraceFile: RegenerateTraceFileName failed");
        return false;
    }
    if (rename(fileName.c_str(), newFileName.c_str())) {
        HILOG_ERROR(LOG_CORE, "RenameTraceFile: rename trace file failed, source file:%{public}s, new file:%{public}s.",
            fileName.c_str(), newFileName.c_str());
        return false;
    }
    HILOG_INFO(LOG_CORE, "RenameTraceFile: rename trace file success, source file:%{public}s, new file:%{public}s.",
            fileName.c_str(), newFileName.c_str());
    return true;
}

void ConvertLocalTimeToUt(const std::string& timeStr, uint64_t& traceStartTime)
{
    struct tm timeInfo = {};
    strptime(timeStr.c_str(), "%Y%m%d%H%M%S", &timeInfo);
    traceStartTime = static_cast<uint64_t>(mktime(&timeInfo));
}

bool GetStartAndEndTraceUtTimeFromFileName(const std::string& fileName, uint64_t& traceStartTime, uint64_t& traceEndTime)
{
    struct tm timeInfo = {};
    uint32_t number = 0;

    if (sscanf_s(fileName.c_str(), "trace_%4d%2d%2d%2d%2d%2d@%*[^_]%u.sys", 
               &timeInfo.tm_year, &timeInfo.tm_mon, &timeInfo.tm_mday, 
               &timeInfo.tm_hour, &timeInfo.tm_min, &timeInfo.tm_sec, 
               &number) == -1) {
        HILOG_ERROR(LOG_CORE, "sscanf_s failed.");
        return false;
    }
    timeInfo.tm_year -= 1900;
    timeInfo.tm_mon -= 1;
    time_t timestamp = mktime(&timeInfo);
    if (timestamp == -1) {
        HILOG_ERROR(LOG_CORE, "mktime failed");
        return false;
    }
    traceStartTime = static_cast<uint64_t>(timestamp);
    traceEndTime = traceStartTime + static_cast<uint64_t>(number);
    return true;
}

void RefreshTraceVec(std::vector<TraceFileInfo>& traceFileVec, std::vector<TraceFileInfo>& cacheFileVec)
{
    traceFileVec.clear();
    cacheFileVec.clear();
    std::vector<FileWithTime> traceFileList;
    std::vector<FileWithTime> cacheFileList;
    GetTraceFilesInDir(traceFileList, TRACE_SNAPSHOT);
    GetTraceFilesInDir(cacheFileList, TRACE_CACHE);
    for (size_t i = 0; i < traceFileList.size(); i++) {
        TraceFileInfo traceFileInfo;
        traceFileInfo.filename = TRACE_FILE_DEFAULT_DIR + traceFileList[i].filename;
        if (!GetStartAndEndTraceUtTimeFromFileName(traceFileInfo.filename, traceFileInfo.traceStartTime, traceFileInfo.traceEndTime)) {
            continue;
        }
        traceFileInfo.fileSize = traceFileList[i].fileSize;
        traceFileVec.push_back(traceFileInfo);
        HILOG_INFO(LOG_CORE,
            "filename:%{public}s, traceStartTime:(%{public}" PRIu64 "), traceEndTime:(%{public}" PRIu64 "), filesize:(%{public}" PRIu64 ").",
            traceFileInfo.filename.c_str(), traceFileInfo.traceStartTime, traceFileInfo.traceEndTime, traceFileInfo.fileSize);
    }
    for (size_t i = 0; i < cacheFileList.size(); i++) {
        TraceFileInfo cacheFileInfo;
        cacheFileInfo.filename = TRACE_FILE_DEFAULT_DIR + cacheFileList[i].filename;
        if (!GetStartAndEndTraceUtTimeFromFileName(cacheFileInfo.filename, cacheFileInfo.traceStartTime, cacheFileInfo.traceEndTime)) {
            continue;
        }
        cacheFileInfo.fileSize = cacheFileList[i].fileSize;
        cacheFileVec.push_back(cacheFileInfo);
        HILOG_INFO(LOG_CORE,
            "filename:%{public}s, traceStartTime:(%{public}" PRIu64 "), traceEndTime:(%{public}" PRIu64 "), filesize:(%{public}" PRIu64 ").",
            cacheFileInfo.filename.c_str(), cacheFileInfo.traceStartTime, cacheFileInfo.traceEndTime, cacheFileInfo.fileSize);
    }
}

} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS
