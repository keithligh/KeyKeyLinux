# Walkthrough Artifact — Ubuntu 24.04 Docker Development Setup

## 1. Mission & Scope

- **Verbatim Request:**
  > clone this repo and use docker to setup ubuntu and continue the development
  >
  > https://github.com/keithligh/KeyKeyUbuntu
  >
  > Our own repo is https://github.com/keithligh/KeyKeyLinux
- **Plan & Impact:** `docs/governance/Implementation_Plan_UbuntuDockerDev.md`, `docs/governance/System_Impact_UbuntuDockerDev.md`
- **In-Scope Deliverables:**
  - Cloned `KeyKeyUbuntu` into `d:\Projects\Antigravity\KeyKeyLinux`, converted local Git object format from `sha256` to `sha1` preserving all 94 upstream commits (so `origin` at `https://github.com/keithligh/KeyKeyLinux.git` accepts pushes), and normalized working-tree line endings to LF.
  - Added reproducible Ubuntu 24.04 Docker development environment (`docker/ubuntu-dev.Dockerfile`, `docker-compose.yml`, `.dockerignore`, `.gitattributes`).
  - Built and started `keykey-ubuntu-dev` and verified native Linux build, Rust unit tests, headless GTK/IBus smoke suite, and Ubuntu `.deb` packaging inside the container.
- **Explicit Exclusions:**
  - No `git push` to GitHub (gated external-facing action awaiting explicit Human Architect approval).
  - No changes to protected release manifests (`releases.json`, `releases/*.json`, `asga.policy.json`) or upstream package metadata (`Packaging/ubuntu/debian/control`).

## 2. What Changed

- **`.gitattributes` (Created):** Enforces LF line endings across shell scripts, Makefiles, Debian maintainer scripts, source files, and Docker configs while marking binary assets (`.klm`, `.deb`, `.mo`, `.png`, `.ico`, `.o`, `.a`, `.so`) as binary.
- **`.dockerignore` (Created):** Excludes `.git`, `.antigravity`, `build`, `dist`, `EngineRust/target`, `*.deb`, and `*.o` from Docker build context.
- **`docker/ubuntu-dev.Dockerfile` (Created):** Ubuntu 24.04 (`ubuntu:24.04`) development image with `build-essential`, `pkg-config`, official Ubuntu `cargo-1.85` / `rustc-1.85` (symlinked into `/usr/local/bin/` to support `EngineRust/Cargo.lock` `version = 4`), GTK3/IBus/SQLite/ICU/X11 dev libraries, `fonts-noto-cjk` + `fonts-hanazono` + `fontconfig`, `dpkg-dev`, `gettext`, `python3`, `xvfb`, `dbus-x11`, generated UTF-8 locales (`en_US`, `zh_HK`, `zh_TW`, `zh_CN`), and `LANG=en_US.UTF-8` + `LC_MESSAGES=en_US.UTF-8` (without `LC_ALL` so GNU `gettext` honors `LANGUAGE=zh_CN`).
- **`docker-compose.yml` (Created):** Defines the persistent `ubuntu-dev` (`keykey-ubuntu-dev`) service mounting `.` at `/workspace` and isolating `/workspace/EngineRust/target` on a Linux-native named volume (`keykey_rust_target`).

## 3. Why This Is the Most Elegant Path

- Uses 100% official signed Ubuntu 24.04 apt packages (`cargo-1.85`/`rustc-1.85` instead of ad-hoc `curl | sh` installers) and mirrors the exact target OS and locale behavior (`LANG=en_US.UTF-8`, `LC_MESSAGES=en_US.UTF-8`, no `LC_ALL`) so `./Tools/build-linux.sh`, `cargo test`, `./Tools/smoke-linux.sh`, and `./Packaging/ubuntu/build-deb.sh` run unmodified with zero environment workarounds.
- Preserves all 94 commits of upstream history via binary-exact `git fast-export | git fast-import` into `sha1` format rather than squashing history or failing later on push to `KeyKeyLinux`.
- Independently audited and approved by `asga-poet` (`conversationId: 942be723-7502-4db1-8b9f-76e2d3b2c773`).

## 4. Verification Performed

- **Git & LF integrity:**
  - `git rev-parse --show-object-format` -> `sha1`; `git rev-list --count HEAD` -> `94`; `git remote -v` -> `origin https://github.com/keithligh/KeyKeyLinux.git`.
  - `Databases/KeyKeyLexicon.klm` SHA-256 identical before and after conversion: `92222DDF0441DDD2C1FEFC1DF3B328EAD3B8F916D238DC741554DACDDCE7507B`.
  - LF verified (`hasCR=False`) on `Tools/build-linux.sh`, `Tools/smoke-linux.sh`, `Packaging/ubuntu/build-deb.sh`, `Packaging/ubuntu/debian/postinst`, `.gitattributes`, `.dockerignore`, `docker/ubuntu-dev.Dockerfile`, and `docker-compose.yml`.
- **Docker & KeyKey end-to-end suite (zero env overrides):**
  - `docker compose up -d --build` -> `keykey-ubuntu-dev` running `Ubuntu 24.04.5 LTS`, `rustc 1.85.1`, `cargo 1.85.1`.
  - `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` -> exit 0; built all 5 binaries (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`) and `zh_HK`/`zh_TW`/`zh_CN` `.mo` catalogs.
  - `docker compose exec -T ubuntu-dev cargo test --manifest-path EngineRust/Cargo.toml --offline` -> exit 0; `96 passed; 0 failed`.
  - `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` -> exit 0; `SMOKE OK` (including `xvfb-run` GTK3 `--prefs-sync-selftest`, `--parity-selftest`, `zh_CN` gettext check, and `fonts-hanazono` U+2011E Plane-2 check).
  - `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` -> exit 0; built `dist/keykey_1.0.75_amd64.deb` (`30,005,836` bytes), verified via `dpkg-deb --info`.
- **Enforcement log (`.antigravity/asga-enforcement.log`):** One `BLOCKED` entry (`2026-12-26 13:05:38 +0800`, `shell-guard`) for an unexecuted read-only diagnostic `python3 -c` command during locale troubleshooting; replaced with direct shell verification. No unresolved errors remain.

## 5. Deferred Items

None.

## 6. Verdict

VERDICT: APPROVE
