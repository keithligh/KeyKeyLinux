use std::env;
use std::path::PathBuf;
use std::process::Command;

fn main() {
    let target_os = env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    if target_os != "linux" {
        return;
    }

    println!("cargo:rerun-if-changed=src/linux_text.c");
    println!("cargo:rerun-if-changed=build.rs");

    let out_dir = PathBuf::from(env::var("OUT_DIR").expect("OUT_DIR"));
    let obj = out_dir.join("linux_text.o");
    let lib = out_dir.join("libkk_linux_text.a");

    let mut cc = Command::new(env::var("CC").unwrap_or_else(|_| "cc".to_string()));
    cc.args(["-c", "-fPIC", "-O2", "-std=c11", "src/linux_text.c", "-o"]);
    cc.arg(&obj);

    if let Ok(output) = Command::new("pkg-config")
        .args(["--cflags", "icu-uc", "icu-i18n"])
        .output()
    {
        if output.status.success() {
            let flags = String::from_utf8_lossy(&output.stdout);
            for flag in flags.split_whitespace() {
                cc.arg(flag);
            }
        }
    }

    let status = cc.status().expect("failed to spawn C compiler for linux_text.c");
    if !status.success() {
        panic!("failed to compile src/linux_text.c");
    }

    let ar = env::var("AR").unwrap_or_else(|_| "ar".to_string());
    let status = Command::new(ar)
        .args(["rcs"])
        .arg(&lib)
        .arg(&obj)
        .status()
        .expect("failed to spawn ar");
    if !status.success() {
        panic!("failed to archive libkk_linux_text.a");
    }

    println!("cargo:rustc-link-search=native={}", out_dir.display());
    println!("cargo:rustc-link-lib=static=kk_linux_text");
    println!("cargo:rustc-link-lib=icuuc");
    println!("cargo:rustc-link-lib=icui18n");
    println!("cargo:rustc-link-lib=icudata");
    println!("cargo:rustc-link-lib=sqlite3");
}
