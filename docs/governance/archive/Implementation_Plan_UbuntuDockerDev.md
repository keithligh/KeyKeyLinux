# Implementation Plan — Ubuntu 24.04 Docker Development Setup

## 1. Verbatim Request & Scope Check

> clone this repo and use docker to setup ubuntu and continue the development
>
> https://github.com/keithligh/KeyKeyUbuntu
>
> Our own repo is https://github.com/keithligh/KeyKeyLinux

**Scope size:** Medium (workspace bootstrap + containerized Ubuntu 24.04 development environment).
- Clones `https://github.com/keithligh/KeyKeyUbuntu` into `D:\Projects\Antigravity\KeyKeyLinux` and configures `origin` -> `https://github.com/keithligh/KeyKeyLinux.git`.
- Re-imports the 94-commit history from `KeyKeyUbuntu` (`object-format=sha256`) into a matching `sha1` Git repository so `origin` (`KeyKeyLinux`, which is `object-format=sha1` on GitHub) can accept pushes without object-format rejection, while preserving every commit, author, timestamp, message, and tree.
- Normalizes working-tree line endings to LF (`.gitattributes` + repo-local `core.autocrlf=false`) because Windows Git checked out `.sh`, `Makefile`, and Debian maintainer scripts with CRLF (`\r\n`), which breaks execution inside Linux Docker.
- Adds a reproducible Ubuntu 24.04 Docker development environment (`docker/ubuntu-dev.Dockerfile`, `docker-compose.yml`, `.dockerignore`) containing the full Rust, C/GTK3, IBus, ICU, SQLite, gettext, CJK/HKSCS fonts (`fonts-noto-cjk`, `fonts-hanazono`), `xvfb`, and `dpkg-dev` toolchain.
- Builds the container, brings up the `ubuntu-dev` service, and verifies the complete Linux build (`./Tools/build-linux.sh`), smoke test suite (`./Tools/smoke-linux.sh`), and Debian package build (`./Packaging/ubuntu/build-deb.sh`) inside Ubuntu Docker.
- Does **not** push to GitHub (gated external action) and does **not** alter `releases.json`, `releases/*.json`, or `asga.policy.json`.

## 2. Objective & Forensic Link

- **Objective:** Establish a clean, verified Ubuntu 24.04 Docker development environment on Windows for `KeyKeyLinux` (cloned from `KeyKeyUbuntu`), ready for immediate continued development, testing, and `.deb` packaging.
- **Forensic Link:** New feature / environment setup — no RCA required.

## 3. SSOT Map

- **Product Truth:** User request above + `README.en.md` ("Build from source" Ubuntu 24.04 dependencies), `Packaging/ubuntu/debian/control`, `Linux/Makefile`, and `Tools/smoke-linux.sh`.
- **Plan:** `docs/governance/Implementation_Plan_UbuntuDockerDev.md` + `docs/governance/System_Impact_UbuntuDockerDev.md`.
- **Owners:**
  - `docker/ubuntu-dev.Dockerfile` — canonical Ubuntu 24.04 development image definition (toolchain, runtime libs, CJK/Plane-2 fonts, locales, headless Xvfb).
  - `docker-compose.yml` — canonical local Docker development service (`ubuntu-dev`), workspace bind mount, and Linux-native Cargo target volume.
  - `.dockerignore` — canonical Docker build context exclusion list.
  - `.gitattributes` — canonical cross-platform LF line-ending contract for Linux scripts, build files, and source files.
- **Mirrors:** None.
- **Retirement:** None.

## 4. Planned Changes per File

- **Create** `.gitattributes` — enforce LF line endings across shell scripts, Makefiles, Debian packaging scripts, C/Rust/Python sources, `.cin` tables, `.po`/`.pot` catalogs, desktop/XML manifests, and Docker files; mark binary assets (`*.klm`, `*.deb`, `*.png`, `*.ico`, `*.mo`) as binary.
- **Create** `.dockerignore` — exclude `.git`, `build`, `dist`, `EngineRust/target`, and `.antigravity` from Docker build context.
- **Create** `docker/ubuntu-dev.Dockerfile` — Ubuntu 24.04 (`ubuntu:24.04`) dev image with `build-essential`, `pkg-config`, `cargo-1.85`, `rustc-1.85` (official Ubuntu 24.04 apt packages symlinked into `/usr/local/bin/{cargo,rustc,rustdoc}`, required because `EngineRust/Cargo.lock` uses lockfile `version = 4` which Ubuntu 24.04's unversioned `cargo` 1.75 rejects), `libgtk-3-dev`, `libibus-1.0-dev`, `ibus`, `libsqlite3-dev`, `libicu-dev`, `libx11-dev`, `libxi-dev`, `fonts-noto-cjk`, `fonts-hanazono`, `fontconfig`, `dpkg-dev`, `gettext`, `python3`, `xvfb`, `dbus-x11`, `xauth`, `locales`, `desktop-file-utils`, `shared-mime-info`, `hicolor-icon-theme`, `libglib2.0-bin`, `git`, `ca-certificates`, `curl`, `sudo`, plus UTF-8 locales (`en_US.UTF-8`, `zh_HK.UTF-8`, `zh_TW.UTF-8`, `zh_CN.UTF-8`), `LANG=en_US.UTF-8` / `LC_MESSAGES=en_US.UTF-8` (without `LC_ALL`, so GNU `gettext` honors `LANGUAGE=zh_CN` during smoke tests), and `fc-cache -f`.
- **Create** `docker-compose.yml` — defines `ubuntu-dev` service building `docker/ubuntu-dev.Dockerfile`, mounting `.` at `/workspace`, mounting a named Linux volume (`keykey_rust_target`) at `/workspace/EngineRust/target` for fast ext4 Cargo compilation, `init: true`, `tty: true`, `stdin_open: true`, keeping the container running for `docker compose exec ubuntu-dev ...`.
- **Modify (only if verified necessary during Docker `.deb` test)** `Packaging/ubuntu/build-deb.sh` — only if `dpkg-deb` rejects Windows-bind-mounted `DEBIAN/` directory permissions (`0777`), stage the `.deb` root in a native Linux temp directory (`mktemp -d`) before writing the final `.deb` to `$ROOT_DIR/dist/`.

## 5. Anti-Overengineering Justification & Risks / Rollback

- **Justification:** A single `ubuntu:24.04` Dockerfile + single-service `docker-compose.yml` is the minimal reproducible setup that matches the target OS (`Ubuntu 24.04`), runs all native build/smoke/packaging checks including GTK3 `--prefs-sync-selftest` under `xvfb-run` and HKSCS Plane-2 font coverage, and avoids slow NTFS Cargo builds via a named volume. No bloated full-desktop VNC stack is added unless requested.
- **Risks & Mitigations:**
  - *Git `sha256` vs `sha1` remote mismatch:* `KeyKeyUbuntu` uses `sha256` object format while `KeyKeyLinux` uses `sha1`. Mitigated by converting the local repo via `git fast-export --all` -> `git fast-import` into a `sha1` repo and verifying identical tree contents (`git diff` / file hash check) and commit count (94).
  - *Windows CRLF checkout breaking bash/dpkg:* Mitigated by `.gitattributes` + `core.autocrlf=false` + `git checkout-index --force --all` (or `git reset --hard`) and verifying `hasCR=False` on all scripts.
  - *Windows bind-mount permissions on `dpkg-deb`:* Verified empirically by running `./Packaging/ubuntu/build-deb.sh` inside `ubuntu-dev`.
- **Rollback:** `docker compose down -v`, delete the 4 new Docker/gitattributes files, or re-clone `KeyKeyUbuntu`.

## 6. Verification Plan

1. Verify Git repo state: `git rev-parse --show-object-format` returns `sha1`, `git rev-list --count HEAD` equals `94` (before new commit), `git remote -v` points `origin` to `https://github.com/keithligh/KeyKeyLinux.git`, and `.sh` / `Makefile` / `debian/*` files have LF endings (`hasCR=False`).
2. Build and start the container: `docker compose up -d --build`.
3. Run native build inside Ubuntu 24.04 container: `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh`.
4. Run full smoke suite (including GTK3 `xvfb-run` `--prefs-sync-selftest`, `--parity-selftest`, HKSCS Plane-2 font check, localized `.cin` and IBus gettext checks): `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh`.
5. Run `.deb` package build and inspect resulting `.deb`: `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` and `dpkg-deb --info` / `dpkg-deb --contents`.
6. Review by `the-poet` (`asga-poet` independent subagent) for Dignity and Harmony.
