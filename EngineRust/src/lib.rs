//! KeyKey 2026 Pure-Rust Linguistic Engine.
//!
//! Zero external crates: uses Rust `std` plus platform inbox libraries
//! (Windows `winsqlite3.dll`, macOS `libsqlite3` / CoreFoundation, Linux
//! `libsqlite3` / GLib / iconv) and zero-copy memory-mapped lexicons
//! (`KeyKeyLexicon.klm`).

pub mod atomic_io;
pub mod cantonese;
pub mod cin;
pub mod engine;
pub mod ffi;
pub mod hkscs;
pub mod klm;
pub mod mandarin;
pub mod pinyin;
pub mod plist;
pub mod tc2sc;
pub mod user_db;
pub mod viterbi;
#[cfg(windows)]
pub mod win_ffi;
#[cfg(target_os = "macos")]
pub mod macos_ffi;
#[cfg(target_os = "macos")]
pub use macos_ffi as win_ffi;
#[cfg(target_os = "linux")]
pub mod linux_ffi;
#[cfg(target_os = "linux")]
pub use linux_ffi as win_ffi;
