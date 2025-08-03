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

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <memory>
#include <string>
#include <thread>

#include "trace_dump_executor.h"
#include "trace_source.h"
#include "trace_content.h"
#include "hitrace_define.h"

using namespace testing;
using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace HiviewDFX {
namespace Hitrace {
// Mock TraceContent类
class MockTraceFileHdrContent : public ITraceFileHdrContent {
public:
    MockTraceFileHdrContent() : ITraceFileHdrContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

class MockTraceBaseInfoContent : public TraceBaseInfoContent {
public:
    MockTraceBaseInfoContent() : TraceBaseInfoContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

class MockTraceEventFmtContent : public TraceEventFmtContent {
public:
    MockTraceEventFmtContent() : TraceEventFmtContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

class MockTraceCpuRawContent : public ITraceCpuRawContent {
public:
    MockTraceCpuRawContent() : ITraceCpuRawContent(-1, "", "", false,
        TraceDumpRequest{TraceDumpType::TRACE_SNAPSHOT, 0, false, 0, 0, 0}) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));

    void SetDumpStatus(TraceErrorCode status)
    {
        dumpStatus_ = status;
    }

    void SetTimeStamps(uint64_t firstPageTime, uint64_t lastPageTime)
    {
        firstPageTimeStamp_ = firstPageTime;
        lastPageTimeStamp_ = lastPageTime;
    }

    void SetOverflow(bool overflow)
    {
        isOverFlow_ = overflow;
    }
};

class MockTraceCmdLinesContent : public TraceCmdLinesContent {
public:
    MockTraceCmdLinesContent() : TraceCmdLinesContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

class MockTraceTgidsContent : public TraceTgidsContent {
public:
    MockTraceTgidsContent() : TraceTgidsContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

class MockTraceHeaderPageContent : public ITraceHeaderPageContent {
public:
    MockTraceHeaderPageContent() : ITraceHeaderPageContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

class MockTracePrintkFmtContent : public ITracePrintkFmtContent {
public:
    MockTracePrintkFmtContent() : ITracePrintkFmtContent(-1, "", "", false) {}
    MOCK_METHOD(bool, WriteTraceContent, (), (override));
};

// Mock ITraceSource类
class MockTraceSource : public ITraceSource {
public:
    MOCK_METHOD(shared_ptr<ITraceFileHdrContent>, GetTraceFileHeader, (), (override));
    MOCK_METHOD(shared_ptr<TraceBaseInfoContent>, GetTraceBaseInfo, (), (override));
    MOCK_METHOD(shared_ptr<ITraceCpuRawContent>, GetTraceCpuRaw, (const TraceDumpRequest& request), (override));
    MOCK_METHOD(shared_ptr<ITraceHeaderPageContent>, GetTraceHeaderPage, (), (override));
    MOCK_METHOD(shared_ptr<ITracePrintkFmtContent>, GetTracePrintkFmt, (), (override));
    MOCK_METHOD(shared_ptr<TraceEventFmtContent>, GetTraceEventFmt, (), (override));
    MOCK_METHOD(shared_ptr<TraceCmdLinesContent>, GetTraceCmdLines, (), (override));
    MOCK_METHOD(shared_ptr<TraceTgidsContent>, GetTraceTgids, (), (override));
    MOCK_METHOD(shared_ptr<ITraceCpuRawRead>, GetTraceCpuRawRead, (const TraceDumpRequest& request), (override));
    MOCK_METHOD(shared_ptr<ITraceCpuRawWrite>, GetTraceCpuRawWrite, (const uint64_t taskId), (override));
    MOCK_METHOD(string, GetTraceFilePath, (), (override));
    MOCK_METHOD(bool, UpdateTraceFile, (const string& traceFilePath), (override));
};

class TraceDumpStrategyMockTest : public testing::Test {
protected:
    void SetUp() override {
        mockTraceSource_ = make_shared<MockTraceSource>();
        mockFileHdr_ = make_shared<MockTraceFileHdrContent>();
        mockBaseInfo_ = make_shared<MockTraceBaseInfoContent>();
        mockEventFmt_ = make_shared<MockTraceEventFmtContent>();
        mockCpuRaw_ = make_shared<MockTraceCpuRawContent>();
        mockCmdLines_ = make_shared<MockTraceCmdLinesContent>();
        mockTgids_ = make_shared<MockTraceTgidsContent>();
        mockHeaderPage_ = make_shared<MockTraceHeaderPageContent>();
        mockPrintkFmt_ = make_shared<MockTracePrintkFmtContent>();
        // 设置默认的mock行为
        SetupDefaultMockBehaviors();
    }

    void SetupDefaultMockBehaviors() {
        // 设置ITraceSource的默认行为
        EXPECT_CALL(*mockTraceSource_, GetTraceFileHeader()).WillRepeatedly(Return(mockFileHdr_));
        EXPECT_CALL(*mockTraceSource_, GetTraceBaseInfo()).WillRepeatedly(Return(mockBaseInfo_));
        EXPECT_CALL(*mockTraceSource_, GetTraceEventFmt()).WillRepeatedly(Return(mockEventFmt_));
        EXPECT_CALL(*mockTraceSource_, GetTraceCpuRaw(_)).WillRepeatedly(Return(mockCpuRaw_));
        EXPECT_CALL(*mockTraceSource_, GetTraceCmdLines()).WillRepeatedly(Return(mockCmdLines_));
        EXPECT_CALL(*mockTraceSource_, GetTraceTgids()).WillRepeatedly(Return(mockTgids_));
        EXPECT_CALL(*mockTraceSource_, GetTraceHeaderPage()).WillRepeatedly(Return(mockHeaderPage_));
        EXPECT_CALL(*mockTraceSource_, GetTracePrintkFmt()).WillRepeatedly(Return(mockPrintkFmt_));
        EXPECT_CALL(*mockTraceSource_, GetTraceFilePath()).WillRepeatedly(Return("/data/test/trace_file"));
        // 设置TraceContent的默认行为
        EXPECT_CALL(*mockFileHdr_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockBaseInfo_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockEventFmt_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockCpuRaw_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockCmdLines_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockTgids_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockHeaderPage_, WriteTraceContent()).WillRepeatedly(Return(true));
        EXPECT_CALL(*mockPrintkFmt_, WriteTraceContent()).WillRepeatedly(Return(true));
    }

    shared_ptr<MockTraceSource> mockTraceSource_;
    shared_ptr<MockTraceFileHdrContent> mockFileHdr_;
    shared_ptr<MockTraceBaseInfoContent> mockBaseInfo_;
    shared_ptr<MockTraceEventFmtContent> mockEventFmt_;
    shared_ptr<MockTraceCpuRawContent> mockCpuRaw_;
    shared_ptr<MockTraceCmdLinesContent> mockCmdLines_;
    shared_ptr<MockTraceTgidsContent> mockTgids_;
    shared_ptr<MockTraceHeaderPageContent> mockHeaderPage_;
    shared_ptr<MockTracePrintkFmtContent> mockPrintkFmt_;
};

void TestAllStrategyExecuteResult(shared_ptr<ITraceSource> source, const TraceDumpRet& expectRet)
{
    vector<unique_ptr<ITraceDumpStrategy>> strategies;
    strategies.push_back(make_unique<SnapshotTraceDumpStrategy>());
    strategies.push_back(make_unique<RecordTraceDumpStrategy>());
    strategies.push_back(make_unique<CacheTraceDumpStrategy>());
    strategies.push_back(make_unique<AsyncTraceWriteStrategy>());
    TraceDumpRequest request = {
        TraceDumpType::TRACE_SNAPSHOT,
        0,
        false,
        0,
        numeric_limits<uint64_t>::max(),
        0
    };
    for (auto& strategy : strategies) {
        TraceDumpRet result = strategy->Execute(source, request);
        EXPECT_EQ(result.code, expectRet.code);
        EXPECT_STREQ(result.outputFile, expectRet.outputFile);
        EXPECT_EQ(result.traceStartTime, expectRet.traceStartTime);
        EXPECT_EQ(result.traceEndTime, expectRet.traceEndTime);
    }
}
/**
 * @tc.name: TraceContentPtrErrorTest001
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest001, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceFileHeader()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest002
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest002, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceBaseInfo()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest003
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest003, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceEventFmt()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest004
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest004, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceCpuRaw(_)).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest005
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest005, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceCmdLines()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest006
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest006, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceTgids()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest007
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest007, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTraceHeaderPage()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceContentPtrErrorTest009
 * @tc.desc: 测试在创建TraceContentPtr失败时的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceContentPtrErrorTest009, TestSize.Level2)
{
    EXPECT_CALL(*mockTraceSource_, GetTracePrintkFmt()).WillOnce(Return(nullptr));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::WRITE_TRACE_INFO_ERROR, "", 0, 0});
}

/**
 * @tc.name: TraceDumpStrategyCommonTest001
 * @tc.desc: 测试全量策略在正常情况下的执行
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, TraceDumpStrategyCommonTest001, TestSize.Level2)
{
    EXPECT_CALL(*mockCpuRaw_, WriteTraceContent())
        .WillOnce(DoAll(
            Invoke([this]() {
                mockCpuRaw_->SetDumpStatus(TraceErrorCode::SUCCESS);
                mockCpuRaw_->SetTimeStamps(1000, 2000);
                return true;
            }),
            Return(true)
        ));
    TestAllStrategyExecuteResult(mockTraceSource_, {TraceErrorCode::SUCCESS, "/data/test/trace_file", 1000, 2000});
}

/**
 * @tc.name: MockCpuRawContentDumpStatusTest001
 * @tc.desc: 测试MockTraceCpuRawContent中dumpStatus_的设置
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, MockCpuRawContentDumpStatusTest001, TestSize.Level2)
{
    // 设置WriteTraceContent返回false，并设置dumpStatus_为错误状态
    EXPECT_CALL(*mockCpuRaw_, WriteTraceContent())
        .WillOnce(DoAll(
            Invoke([this]() {
                // 在WriteTraceContent被调用时设置dumpStatus_
                mockCpuRaw_->SetDumpStatus(TraceErrorCode::WRITE_TRACE_INFO_ERROR);
                mockCpuRaw_->SetTimeStamps(5000, 10000);
                return false;
            }),
            Return(false)
        ));

    SnapshotTraceDumpStrategy strategy;
    TraceDumpRequest request = {
        TraceDumpType::TRACE_SNAPSHOT,
        0,
        false,
        0,
        numeric_limits<uint64_t>::max(),
        0
    };

    TraceDumpRet result = strategy.Execute(mockTraceSource_, request);
    EXPECT_EQ(result.code, TraceErrorCode::WRITE_TRACE_INFO_ERROR);
    EXPECT_EQ(result.traceStartTime, 5000);
    EXPECT_EQ(result.traceEndTime, 10000);
}

/**
 * @tc.name: MockCpuRawContentOverflowTest001
 * @tc.desc: 测试MockTraceCpuRawContent中溢出状态的处理
 * @tc.type: FUNC
 */
HWTEST_F(TraceDumpStrategyMockTest, MockCpuRawContentOverflowTest001, TestSize.Level2)
{
    // 设置WriteTraceContent返回true，但设置溢出状态
    EXPECT_CALL(*mockCpuRaw_, WriteTraceContent())
        .WillOnce(DoAll(
            Invoke([this]() {
                // 在WriteTraceContent被调用时设置dumpStatus_和溢出状态
                mockCpuRaw_->SetDumpStatus(TraceErrorCode::SUCCESS);
                mockCpuRaw_->SetOverflow(true);
                mockCpuRaw_->SetTimeStamps(1000, 2000);
                return true;
            }),
            Return(true)
        ));

    RecordTraceDumpStrategy strategy;
    TraceDumpRequest request = {
        TraceDumpType::TRACE_RECORDING,
        0,
        false,
        0,
        numeric_limits<uint64_t>::max(),
        0
    };

    TraceDumpRet result = strategy.Execute(mockTraceSource_, request);
    EXPECT_EQ(result.code, TraceErrorCode::SUCCESS);
    EXPECT_EQ(result.traceStartTime, 1000);
    EXPECT_EQ(result.traceEndTime, 2000);
}
} // namespace Hitrace
} // namespace HiviewDFX
} // namespace OHOS