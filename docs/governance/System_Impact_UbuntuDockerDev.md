# System Impact — Ubuntu 24.04 Docker Development Setup

## Surfaces Touched

- **Repository VCS metadata:** Local `.git` object format converted from `sha256` (`KeyKeyUbuntu`) to `sha1` (matching `KeyKeyLinux`), preserving all 94 upstream commits and setting `origin` to `https://github.com/keithligh/KeyKeyLinux.git`.
- **Line-ending contract:** `.gitattributes` added to enforce LF on all text/script/source files across Windows hosts and Linux containers.
- **Containerized Build & Test Environment:** `docker/ubuntu-dev.Dockerfile`, `docker-compose.yml`, and `.dockerignore` added for Ubuntu 24.04 native builds, headless GTK/IBus smoke verification, and `.deb` packaging.

## Consumers Traced

- `Tools/build-linux.sh` and `Linux/Makefile` — invoke `cargo build --manifest-path EngineRust/Cargo.toml --release --offline`, `gcc`, `pkg-config` (`gtk+-3.0`, `ibus-1.0`, `icu-uc`, `icu-i18n`), and `msgfmt`. All required packages are provisioned in `docker/ubuntu-dev.Dockerfile`.
- `Tools/smoke-linux.sh` — invokes all 5 built binaries, `xvfb-run` for `--prefs-sync-selftest`, `gettext` with compiled `.mo` catalogs, `fc-list :charset=2011E family` (requires `fonts-hanazono` + `fontconfig`), and `python3`. All required tools and fonts are provisioned in `docker/ubuntu-dev.Dockerfile`.
- `Packaging/ubuntu/build-deb.sh` — invokes `dpkg-deb`, `make`, `msgfmt`, and packages binaries, `Databases/KeyKeyLexicon.klm`, `DataTables/*.cin`, desktop/MIME/IBus files, and maintainer scripts into `dist/keykey_1.0.75_amd64.deb`.
- `asga.policy.json` / `releases.json` / `AGENTS.md` — untouched; all existing governance tokens and protected paths remain intact.

## Cascade Risks

- **Cargo target named volume (`keykey_rust_target`):** Mounted at `/workspace/EngineRust/target`, which is already listed in `.gitignore`. Host Windows tools will see an empty directory at `EngineRust/target` while Linux container builds stay fast on native ext4.
- **Line-ending normalization:** Re-checking out the working tree with LF ensures Linux shells and `dpkg-deb` never see `\r`. Does not alter git blob contents (all tracked blobs were already stored as LF in git).
- **`sha256` -> `sha1` history conversion:** Commit hashes change from SHA-256 to SHA-1, which is required to push to the `sha1` `KeyKeyLinux` repository on GitHub. Direct `git fetch` from the `sha256` `KeyKeyUbuntu` remote into this `sha1` repo is not supported by Git (any future upstream sync would use patches or a separate temporary clone).

## Verification Evidence

- **Git conversion & LF normalization:** `git rev-parse --show-object-format` = `sha1`, `git rev-list --count HEAD` = `94`, `origin` = `https://github.com/keithligh/KeyKeyLinux.git`, `Databases/KeyKeyLexicon.klm` SHA-256 identical before and after (`92222DDF0441DDD2C1FEFC1DF3B328EAD3B8F916D238DC741554DACDDCE7507B`), and `Tools/build-linux.sh`, `Tools/smoke-linux.sh`, `Packaging/ubuntu/build-deb.sh`, `Packaging/ubuntu/debian/postinst` all verified `hasCR=False`.
- **Docker build & runtime:** `docker compose up -d --build` built `keykey-linux-ubuntu-dev:24.04` (`Ubuntu 24.04.5 LTS`, `rustc 1.85.1`, `cargo 1.85.1`, `LANG=en_US.UTF-8`, `LC_MESSAGES=en_US.UTF-8`, no `LC_ALL`) and started `keykey-ubuntu-dev`.
- **Native build:** `docker compose exec -T ubuntu-dev ./Tools/build-linux.sh` built all 5 binaries (`keykey-cli`, `keykey-pad`, `keykey-preferences`, `keykey-setup`, `ibus-engine-keykey`) and compiled `zh_HK`/`zh_TW`/`zh_CN` `.mo` catalogs.
- **Rust unit tests:** `docker compose exec -T ubuntu-dev cargo test --manifest-path EngineRust/Cargo.toml --offline` passed `96 passed; 0 failed`.
- **Smoke suite:** `docker compose exec -T ubuntu-dev ./Tools/smoke-linux.sh` passed `SMOKE OK` with zero environment overrides (including `xvfb-run` GTK3 `--prefs-sync-selftest`, `--parity-selftest`, `zh_CN` gettext translation, and `fonts-hanazono` U+2011E coverage).
- **Debian package:** `docker compose exec -T ubuntu-dev ./Packaging/ubuntu/build-deb.sh` produced `dist/keykey_1.0.75_amd64.deb` (`30,005,836` bytes), verified with `dpkg-deb --info`.
