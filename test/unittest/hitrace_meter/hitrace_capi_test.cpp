/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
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

#include <fstream>
#include <regex>
#include <string>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <hilog/log.h>
#include "securec.h"
#include "hitrace/trace.h"
#include "hitrace_osal.h"
#include "parameters.h"

using namespace testing::ext;
using namespace std;
using namespace OHOS::HiviewDFX;
using namespace OHOS::HiviewDFX::HitraceOsal;

#define EXPECTANTLY(exp) (__builtin_expect(!!(exp), true))

namespace OHOS {
namespace HiviewDFX {
namespace HitraceTest {
const string TRACE_MARKER_PATH = "trace_marker";
const string TRACING_ON_PATH = "tracing_on";
const string TRACING_ON = "tracing_on";
const string TRACE_PATH = "trace";
const string TRACE_MARK_WRITE = "tracing_mark_write";
const string TRACE_PATTERN = "\\s*(.*?)-(.*?)\\s+(.*?)\\[(\\d+?)\\]\\s+(.*?)\\s+((\\d+).(\\d+)?):\\s+"
    + TRACE_MARK_WRITE + ": ";
const string TRACE_START = TRACE_PATTERN + "B\\|(.*?)\\|H:";
const string TRACE_FINISH = TRACE_PATTERN + "E\\|";
const string TRACE_ASYNC_START = TRACE_PATTERN + "S\\|(.*?)\\|H:";
const string TRACE_ASYNC_FINISH = TRACE_PATTERN + "F\\|(.*?)\\|H:";
const string TRACE_COUNT = TRACE_PATTERN + "C\\|(.*?)\\|H:";
const string TRACE_PROPERTY = "debug.hitrace.tags.enableflags";
const string KEY_RO_DEBUGGABLE = "ro.debuggable";
const string KEY_APP_NUMBER = "debug.hitrace.app_number";
constexpr uint32_t TASK = 1;
constexpr uint32_t TID = 2;
constexpr uint32_t TGID = 3;
constexpr uint32_t CPU = 4;
constexpr uint32_t DNH2 = 5;
constexpr uint32_t TIMESTAMP = 6;
constexpr uint32_t PID = 9;
constexpr uint32_t TRACE_NAME = 10;
constexpr uint32_t NUM = 11;

constexpr uint32_t TRACE_FMA11 = 11;
constexpr uint32_t TRACE_FMA12 = 12;

constexpr uint64_t HITRACE_TAG = 0xD002D33;
const constexpr OHOS::HiviewDFX::HiLogLabel LABEL = {LOG_CORE, HITRACE_TAG, "Hitrace_TEST"};
const uint64_t TAG = (1ULL << 62);
static string g_traceRootPath;

bool SetProperty(const string& property, const string& value);
string GetProperty(const string& property, const string& value);
bool CleanTrace();
bool CleanFtrace();
bool SetFtrace(const string& filename, bool enabled);

class HitraceNDKTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown() {}
};

void  HitraceNDKTest::SetUpTestCase()
{
    const string debugfsDir = "/sys/kernel/debug/tracing/";
    const string tracefsDir = "/sys/kernel/tracing/";
    if (access((debugfsDir + TRACE_MARKER_PATH).c_str(), F_OK) != -1) {
        g_traceRootPath = debugfsDir;
    } else if (access((tracefsDir + TRACE_MARKER_PATH).c_str(), F_OK) != -1) {
        g_traceRootPath = tracefsDir;
    } else {
        HiLog::Error(LABEL, "Error: Finding trace folder failed");
    }
    CleanFtrace();
}

void HitraceNDKTest::TearDownTestCase()
{
    SetProperty(TRACE_PROPERTY, "0");
    SetFtrace(TRACING_ON, false);
    CleanTrace();
}

void HitraceNDKTest::SetUp()
{
    ASSERT_TRUE(CleanTrace());
    ASSERT_TRUE(SetFtrace(TRACING_ON, true)) << "Setting tracing_on failed.";
    string value = to_string(TAG);
    SetProperty(TRACE_PROPERTY, value);
    HiLog::Info(LABEL, "current tag is %{public}s", GetProperty(TRACE_PROPERTY, "0").c_str());
    ASSERT_TRUE(GetProperty(TRACE_PROPERTY, "-123") == value);
}

struct Param {
    string m_task;
    string m_tid;
    string m_tgid;
    string m_cpu;
    string m_dnh2;
    string m_timestamp;
    string m_pid;
    string m_traceName;
    string m_num;
};

class MyTrace {
    Param m_param;
    bool m_loaded = false;
public:
    MyTrace() : m_loaded(false)
    {
        m_param.m_task = "";
        m_param.m_tid = "";
        m_param.m_tgid = "";
        m_param.m_cpu = "";
        m_param.m_dnh2 = "";
        m_param.m_timestamp = "";
        m_param.m_pid = "";
        m_param.m_traceName = "";
        m_param.m_num = "";
    }

    ~MyTrace()
    {
    }

    // task-pid  ( tig) [cpu] ...1    timestamp: tracing_mark_write: B|pid|traceName
    // task-pid  ( tig) [cpu] ...1    timestamp: tracing_mark_write: E|pid
    void Load(const Param& param)
    {
        m_param.m_task = param.m_task;
        m_param.m_pid = param.m_pid;
        m_param.m_tid = param.m_tid;
        m_param.m_tgid = param.m_tgid;
        m_param.m_cpu = param.m_cpu;
        m_param.m_dnh2 = param.m_dnh2;
        m_param.m_timestamp = param.m_timestamp;
        m_param.m_traceName = param.m_traceName;
        m_param.m_num = param.m_num;
        m_loaded = true;
    }

    string GetTask()
    {
        return m_param.m_task;
    }

    string GetPid()
    {
        if (m_loaded) {
            return m_param.m_pid;
        }
        return "";
    }

    string GetTgid()
    {
        if (m_loaded) {
            return m_param.m_tgid;
        }
        return "";
    }

    string GetCpu()
    {
        if (m_loaded) {
            return m_param.m_cpu;
        }
        return "";
    }

    string GetDnh2()
    {
        if (m_loaded) {
            return m_param.m_dnh2;
        }
        return "";
    }

    string GetTimestamp()
    {
        if (m_loaded) {
            return m_param.m_timestamp;
        }
        return "";
    }

    string GetTraceName()
    {
        if (m_loaded) {
            return m_param.m_traceName;
        }
        return "";
    }

    string GetNum()
    {
        if (m_loaded) {
            return m_param.m_num;
        }
        return "";
    }

    string GetTid()
    {
        if (m_loaded) {
            return m_param.m_tid;
        }
        return "";
    }

    bool IsLoaded() const
    {
        return m_loaded;
    }
};

bool SetProperty(const string& property, const string& value)
{
    bool result = false;
    result = OHOS::system::SetParameter(property, value);
    if (!result) {
        HiLog::Error(LABEL, "Error: setting %s failed", property.c_str());
        return false;
    }
    return true;
}

string GetProperty(const string& property, const string& value)
{
    return OHOS::system::GetParameter(property, value);
}

bool GetTimeDuration(int64_t time1, int64_t time2, int64_t diffRange)
{
    int64_t duration = time2 - time1;
    return (duration > 0) && (duration <= diffRange ? true : false);
}

string& Trim(string& s)
{
    if (s.empty()) {
        return s;
    }
    s.erase(0, s.find_first_not_of(" "));
    s.erase(s.find_last_not_of(" ") + 1);
    return s;
}

int64_t GetTimeStamp(string str)
{
    if (str == "") {
        return 0;
    }
    int64_t time;
    Trim(str);
    time = atol(str.erase(str.find("."), 1).c_str());
    return time;
}

MyTrace GetTraceResult(const string& checkContent, const vector<string>& list)
{
    MyTrace trace;
    if (list.empty() || checkContent == "") {
        return trace;
    }
    regex pattern(checkContent);
    smatch match;
    Param param {""};
    for (int i = list.size() - 1; i >= 0; i--) {
        if (regex_match(list[i],  match, pattern)) {
            param.m_task = match[TASK];
            param.m_tid =  match[TID];
            param.m_tgid = match[TGID];
            param.m_cpu = match[CPU];
            param.m_dnh2 = match[DNH2];
            param.m_timestamp = match[TIMESTAMP];
            param.m_pid = match[PID];
            if (match.size() == TRACE_FMA11) {
                param.m_traceName =   match[TRACE_NAME],
                param.m_num = "";
            } else if (match.size() == TRACE_FMA12) {
                param.m_traceName =   match[TRACE_NAME],
                param.m_num = match[NUM];
            } else {
                param.m_traceName = "";
                param.m_num = "";
            }
            trace.Load(param);
            break;
        }
    }
    return trace;
}

static bool WriteStringToFile(const string& fileName, const string& str)
{
    if (g_traceRootPath.empty()) {
        HiLog::Error(LABEL, "Error: trace path not found.");
        return false;
    }
    ofstream out;
    out.open(g_traceRootPath + fileName, ios::out);
    out << str;
    out.close();
    return true;
}

bool CleanTrace()
{
    if (g_traceRootPath.empty()) {
        HiLog::Error(LABEL, "Error: trace path not found.");
        return false;
    }
    ofstream ofs;
    ofs.open(g_traceRootPath + TRACE_PATH, ofstream::out);
    if (!ofs.is_open()) {
        HiLog::Error(LABEL, "Error: opening trace path failed.");
        return false;
    }
    ofs << "";
    ofs.close();
    return true;
}

static stringstream ReadFile(const string& filename)
{
    stringstream ss;
    char resolvedPath[PATH_MAX] = { 0 };
    if (realpath(filename.c_str(), resolvedPath) == nullptr) {
        fprintf(stderr, "Error: _fullpath %s failed", filename.c_str());
        return ss;
    }
    ifstream fin(resolvedPath);
    if (!fin.is_open()) {
        fprintf(stderr, "opening file: %s failed!", filename.c_str());
        return ss;
    }
    ss << fin.rdbuf();
    fin.close();
    return ss;
}

static bool IsFileExisting(const string& filename)
{
    return access(filename.c_str(), F_OK) != -1;
}

bool SetFtrace(const string& filename, bool enabled)
{
    return WriteStringToFile(filename, enabled ? "1" : "0");
}

bool CleanFtrace()
{
    return WriteStringToFile("set_event", "");
}

string GetFinishTraceRegex(MyTrace& trace)
{
    if (!trace.IsLoaded()) {
        return "";
    } else {
        return "\\s*(.*?)-(" + trace.GetTid() + "?)\\s+(.*?)\\[(\\d+?)\\]\\s+(.*?)\\s+" + "((\\d+).(\\d+)?):\\s+" +
               TRACE_MARK_WRITE + ": E\\|(" + trace.GetPid() + ")|(.*)";
    }
}

vector<string> ReadFile2string(const string& filename)
{
    vector<string> list;
    if (IsFileExisting(filename)) {
        stringstream ss = ReadFile(filename);
        string line;
        while (getline(ss, line)) {
            list.emplace_back(move(line));
        }
    }
    return list;
}

vector<string> ReadTrace()
{
    return ReadFile2string(g_traceRootPath + TRACE_PATH);
}

bool RunCmd(const string& cmdstr)
{
    FILE *fp = popen(cmdstr.c_str(), "r");
    if (fp == nullptr) {
        return false;
    }
    pclose(fp);
    return true;
}

/**
 * @tc.name: Hitrace
 * @tc.desc: test function OH_HiTrace_StartTrace OH_HiTrace_FinishTrace.
 * @tc.type: FUNC
 */
HWTEST_F(HitraceNDKTest, StartTrace_001, TestSize.Level0)
{
    ASSERT_TRUE(CleanTrace());
    ASSERT_TRUE(SetFtrace(TRACING_ON, true)) << "Hitrace Setting tracing_on failed.";
    OH_HiTrace_StartTrace("HitraceStartTrace001");
    OH_HiTrace_FinishTrace();
    ASSERT_TRUE(SetFtrace(TRACING_ON, false)) << "Hitrace Setting tracing_on failed.";
    vector<string> list = ReadTrace();
    MyTrace startTrace = GetTraceResult(TRACE_START + "(HitraceStartTrace001) ", list);
    ASSERT_TRUE(startTrace.IsLoaded()) << "Hitrace Can't find \"B|pid|HitraceStartTrace001\" from trace.";
    MyTrace finishTrace = GetTraceResult(GetFinishTraceRegex(startTrace), list);
    ASSERT_TRUE(finishTrace.IsLoaded()) << "Hitrace Can't find \"E|\" from trace.";
}

/**
 * @tc.name: Hitrace
 * @tc.desc: test function OH_HiTrace_StartAsyncTrace OH_HiTrace_FinishAsyncTrace.
 * @tc.type: FUNC
 */
HWTEST_F(HitraceNDKTest, StartTrace_002, TestSize.Level0)
{
    ASSERT_TRUE(CleanTrace());
    ASSERT_TRUE(SetFtrace(TRACING_ON, true)) << "Setting tracing_on failed.";
    OH_HiTrace_StartAsyncTrace("countTraceTest002", 123);
    OH_HiTrace_FinishAsyncTrace("countTraceTest002", 123);
    ASSERT_TRUE(SetFtrace(TRACING_ON, false)) << "Setting tracing_on failed.";
    vector<string> list = ReadTrace();
    MyTrace startTrace = GetTraceResult(TRACE_ASYNC_START + "(countTraceTest002) (.*)", list);
    ASSERT_TRUE(startTrace.IsLoaded()) << "Can't find \"S|pid|countTraceTest002\" from trace.";
    MyTrace finishTrace =
        GetTraceResult(TRACE_ASYNC_FINISH + startTrace.GetTraceName() + " " + startTrace.GetNum(), list);
    ASSERT_TRUE(finishTrace.IsLoaded()) << "Can't find \"F|\" from trace.";
}

/**
 * @tc.name: Hitrace
 * @tc.desc: test function OH_HiTrace_CountTrace.
 * @tc.type: FUNC
 */
HWTEST_F(HitraceNDKTest, StartTrace_003, TestSize.Level0)
{
    ASSERT_TRUE(CleanTrace());
    ASSERT_TRUE(SetFtrace(TRACING_ON, true)) << "Setting tracing_on failed.";
    OH_HiTrace_CountTrace("countTraceTest003", 1);
    ASSERT_TRUE(SetFtrace(TRACING_ON, false)) << "Setting tracing_on failed.";
    vector<string> list = ReadTrace();
    MyTrace countTrace = GetTraceResult(TRACE_COUNT + "(countTraceTest003) (.*)", list);
    ASSERT_TRUE(countTrace.IsLoaded()) << "Can't find \"C|\" from trace.";
}

} // namespace HitraceTest
} // namespace HiviewDFX
} // namespace OHOS