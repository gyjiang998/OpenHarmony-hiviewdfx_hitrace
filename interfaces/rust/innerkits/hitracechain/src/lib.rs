/*
 * Copyright (C) 2023 Huawei Device Co., Ltd.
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

//! Interface definition for rust APIs of hitracechain.

#[macro_use]
pub mod macros;

use std::ffi::{CString, c_char, c_int, c_ulonglong};
use std::ops::BitOr;

///
pub enum HiTraceFlag {
    /// DEFAULT: default value.
    Default = 0,

    /// trace sync and async call. default: trace sync call only.
    IncludeAsync = 1 << 0,

    /// do not create child span. default: create child span.
    DoNotCreateSpan = 1 << 1,

    /// output tracepoint info in span. default: do not output tracepoint info.
    TpInfo = 1 << 2,

    /// do not output begin and end info. default: output begin and end info.
    NoBeInfo = 1 << 3,

    /// do not add id to log. default: add id to log.
    DoNotEnableLog = 1 << 4,

    /// the trace is triggered by fault.
    FaultTigger = 1 << 5,

    /// output device-to-device tracepoint info in span only. default: do not output device-to-device tracepoint info.
    D2dTpInfo = 1 << 6,
}

/// implementation for translating HiTraceFlag into i32
impl From<HiTraceFlag> for i32 {
    fn from(src: HiTraceFlag) -> i32 {
        match src {
            HiTraceFlag::Default => 0,
            HiTraceFlag::IncludeAsync => 1 << 0,
            HiTraceFlag::DoNotCreateSpan => 1 << 1,
            HiTraceFlag::TpInfo => 1 << 2,
            HiTraceFlag::NoBeInfo => 1 << 3,
            HiTraceFlag::DoNotEnableLog => 1 << 4,
            HiTraceFlag::FaultTigger => 1 << 5,
            HiTraceFlag::D2dTpInfo => 1 >> 6,
        }
    }
}

impl BitOr for HiTraceFlag {
    type Output = i32;

    fn bitor(self, rhs: Self) -> Self::Output {
        i32::from(self) | i32::from(rhs)
    }
}

///
pub enum HiTraceTracepointType {

    /// client send
    Cs = 0,

    /// client receive
    Cr = 1,

    /// server send
    Ss = 2,

    /// server receive
    Sr = 3,

    /// general info
    General = 4,
}

/// implementation for translating HiTraceTracepointType into i32
impl From<HiTraceTracepointType> for i32 {
    fn from(src: HiTraceTracepointType) -> i32 {
        match src {
            HiTraceTracepointType::Cs => 0,
            HiTraceTracepointType::Cr => 1,
            HiTraceTracepointType::Ss => 2,
            HiTraceTracepointType::Sr => 3,
            HiTraceTracepointType::General => 4,
        }
    }
}

///
pub enum HiTraceCommunicationMode {
    /// unspecified communication mode
    Default = 0,

    /// thread-to-thread communication mode
    Thread = 1,

    /// process-to-process communication mode
    Process = 2,

    /// device-to-device communication mode
    Device = 3,
}

/// implementation for translating HiTraceCommunicationMode into i32
impl From<HiTraceCommunicationMode> for i32 {
    fn from(src: HiTraceCommunicationMode) -> i32 {
        match src {
            HiTraceCommunicationMode::Default => 0,
            HiTraceCommunicationMode::Thread => 1,
            HiTraceCommunicationMode::Process => 2,
            HiTraceCommunicationMode::Device => 3,
        }
    }
}

///
#[repr(C)]
pub struct HiTraceIdStruct {
    trace_details: [u64;2],
}

///
pub type HiTraceId = HiTraceIdStruct;

impl HiTraceId {
    ///
    pub fn is_valid(&self) -> bool {
        unsafe {
            HiTraceChainIsValidWrapper(self as *const HiTraceId)
        }
    }

    ///
    pub fn is_flag_enabled(&self, flag: HiTraceFlag) -> bool {
        unsafe {
            HiTraceChainIsFlagEnabledWrapper(self as *const HiTraceId, flag.into())
        }
    }

    ///
    pub fn enable_flag(&mut self, flag: HiTraceFlag) {
        unsafe {
            HiTraceChainEnableFlagWrapper(self as *mut HiTraceId, flag.into());
        }
    }

    ///
    pub fn set_flags(&mut self, flags: i32) {
        unsafe {
            HiTraceChainSetFlagsWrapper(self as *mut HiTraceId, flags);
        }
    }

    ///
    pub fn get_flags(&self) -> i32 {
        unsafe {
            HiTraceChainGetFlagsWrapper(self as *const HiTraceId)
        }
    }

    ///
    pub fn set_chain_id(&mut self, chain_id: u64) {
        unsafe {
            HiTraceChainSetChainIdWrapper(self as *mut HiTraceId, chain_id);
        }
    }

    ///
    pub fn get_chain_id(&self) -> u64 {
        unsafe {
            HiTraceChainGetChainIdWrapper(self as *const HiTraceId)
        }
    }

    ///
    pub fn set_span_id(&mut self, span_id: u64) {
        unsafe {
            HiTraceChainSetSpanIdWrapper(self as *mut HiTraceId, span_id);
        }
    }

    ///
    pub fn get_span_id(&self)-> u64 {
        unsafe {
            HiTraceChainGetSpanIdWrapper(self as *const HiTraceId)
        }
    }

    ///
    pub fn set_parent_span_id(&mut self, parent_span_id: u64) {
        unsafe {
            HiTraceChainSetParentSpanIdWrapper(self as *mut HiTraceId, parent_span_id);
        }
    }

    ///
    pub fn get_parent_span_id(&self) -> u64 {
        unsafe {
            HiTraceChainGetParentSpanIdWrapper(self as *const HiTraceId)
        }
    }
}

/// start a new trace
pub fn begin(name: &str, flags: i32) -> HiTraceId {
    unsafe {
        let name_raw_ptr = CString::new(name).unwrap();
        HiTraceChainBegin(name_raw_ptr.as_ptr() as *const c_char, flags)
    }
}

/// end trace
pub fn end(id: &HiTraceId) {
    unsafe {
        HiTraceChainEnd(id as *const HiTraceId);
    }
}

///
pub fn get_id() -> HiTraceId {
    unsafe {
        HiTraceChainGetId()
    }
}

///
pub fn set_id(id: &HiTraceId) {
    unsafe {
        HiTraceChainSetId(id as *const HiTraceId);
    }
}

///
pub fn clear_id() {
    unsafe {
        HiTraceChainClearId();
    }
}

///
pub fn create_span() -> HiTraceId {
    unsafe {
        HiTraceChainCreateSpan()
    }
}

///
pub fn id_to_bytes<const N: usize>(p_id: &HiTraceId, p_id_array: &[u8; N]) -> i32 {
    let p_id_array_wrapper = p_id_array as *const [c_char; N];
    unsafe {
        HiTraceChainIdToBytes(p_id as *const HiTraceId, p_id_array_wrapper as *const c_char, N as c_int)
    }
}

///
pub fn bytes_to_id<const N: usize>(p_id_array: &[u8; N]) -> HiTraceId {
    let p_id_array_wrapper = p_id_array as *const [c_char; N];
    unsafe {
        HiTraceChainBytesToId(p_id_array_wrapper as *const c_char, N as c_int)
    }
}

extern "C" {
    /// ffi border function
    pub(crate) fn HiTraceChainBegin(name: *const c_char, _flags: c_int) -> HiTraceId;

    /// ffi border function
    pub(crate) fn HiTraceChainEnd(id: *const HiTraceId);

    /// ffi border function
    pub(crate) fn HiTraceChainGetId() -> HiTraceId;

    /// ffi border function
    pub(crate) fn HiTraceChainSetId(id: *const HiTraceId);

    /// ffi border function
    pub(crate) fn HiTraceChainClearId();

    /// ffi border function
    pub(crate) fn HiTraceChainCreateSpan() -> HiTraceId;

    /// ffi border function
    pub(crate) fn HiTraceChainIdToBytes(id: *const HiTraceId, p_id_array: *const c_char, len: c_int) -> c_int;

    /// ffi border function
    pub(crate) fn HiTraceChainBytesToId(p_id_array: *const c_char, len: c_int) -> HiTraceId;

    /// ffi border function
    pub fn HiTraceChainTracepointExWrapper(communication_mode: c_int, trace_type: c_int,
        p_id: *const HiTraceId, fmt: *const c_char, ...);

    /// ffi border function
    pub(crate) fn HiTraceChainIsValidWrapper(p_id: *const HiTraceId) -> bool;

    /// ffi border function
    pub(crate) fn HiTraceChainIsFlagEnabledWrapper(p_id: *const HiTraceId, flag: c_int) -> bool;

    /// ffi border function
    pub(crate) fn HiTraceChainEnableFlagWrapper(p_id: *mut HiTraceId, flag: c_int);

    /// ffi border function
    pub(crate) fn HiTraceChainSetFlagsWrapper(p_id: *mut HiTraceId, flags: c_int);

    /// ffi border function
    pub(crate) fn HiTraceChainGetFlagsWrapper(p_id: *const HiTraceId) -> c_int;

    /// ffi border function
    pub(crate) fn HiTraceChainSetChainIdWrapper(p_id: *mut HiTraceId, chain_id: c_ulonglong);

    /// ffi border function
    pub(crate) fn HiTraceChainGetChainIdWrapper(p_id: *const HiTraceId) -> c_ulonglong;

    /// ffi border function
    pub(crate) fn HiTraceChainSetSpanIdWrapper(p_id: *mut HiTraceId, span_id: c_ulonglong);

    /// ffi border function
    pub(crate) fn HiTraceChainGetSpanIdWrapper(p_id: *const HiTraceId) -> c_ulonglong;

    /// ffi border function
    pub(crate) fn HiTraceChainSetParentSpanIdWrapper(p_id: *mut HiTraceId,
        parent_span_id: c_ulonglong);

    /// ffi border function
    pub(crate) fn HiTraceChainGetParentSpanIdWrapper(p_id: *const HiTraceId) -> c_ulonglong;
}