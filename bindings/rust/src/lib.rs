//! Thin bindings. Link an aUILib binary built for the calling process.
#[cfg(not(all(
    target_pointer_width = "64",
    target_endian = "little",
    any(target_arch = "x86_64", target_arch = "aarch64", target_arch = "riscv64")
)))]
compile_error!("aUILib requires little-endian x86-64, AArch64 or RV64");
#[allow(non_snake_case)]
pub mod sys;
use std::ffi::CString;
use sys::{AuiEdit, AuiRect, AuiSurface};

pub struct Canvas {
    pixels: Vec<u32>,
    width: i32,
    height: i32,
}
impl Canvas {
    pub fn new(width: i32, height: i32, background: u32) -> Self {
        assert!((1..=16384).contains(&width) && (1..=16384).contains(&height));
        Self {
            pixels: vec![background; (width * height) as usize],
            width,
            height,
        }
    }
    pub fn pixels(&self) -> &[u32] {
        &self.pixels
    }
    pub fn round(&mut self, rect: AuiRect, radius: i32, color: u32) {
        assert!(rect.x.unsigned_abs() <= 16384 && rect.y.unsigned_abs() <= 16384);
        assert!([rect.w, rect.h, radius]
            .iter()
            .all(|v| (0..=16384).contains(v)));
        let s = AuiSurface {
            pixels: self.pixels.as_mut_ptr(),
            width: self.width,
            height: self.height,
            stride: self.width,
        };
        // The backing storage remains exclusively borrowed throughout this call.
        unsafe { sys::aui_round(&s, &rect, radius, color) }
    }
}
pub struct Editor {
    state: AuiEdit,
    buffer: Box<[u8]>,
}
impl Editor {
    pub fn new(capacity: usize) -> Self {
        assert!((1..=i32::MAX as usize).contains(&capacity));
        let mut buffer = vec![0u8; capacity].into_boxed_slice();
        // AuiEdit is a C POD of one pointer and integer fields.
        let mut state: AuiEdit = unsafe { std::mem::zeroed() };
        let ok =
            unsafe { sys::aui_edit_init(&mut state, buffer.as_mut_ptr().cast(), capacity as i32) };
        assert_ne!(ok, 0);
        Self { state, buffer }
    }
    pub fn insert(&mut self, text: &str) -> bool {
        let Ok(s) = CString::new(text) else {
            return false;
        };
        if s.as_bytes().len() >= self.buffer.len() {
            return false;
        }
        unsafe { sys::aui_edit_insert(&mut self.state, s.as_ptr()) != 0 }
    }
    pub fn key(&mut self, cmd: i32, extend: bool) {
        unsafe { sys::aui_edit_key(&mut self.state, cmd, extend as i32) }
    }
    pub fn text(&self) -> &str {
        std::str::from_utf8(&self.buffer[..self.state.length as usize])
            .expect("aUILib returned invalid UTF-8")
    }
}
