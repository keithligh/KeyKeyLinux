# Reasoning Artifact — Unauthorized `v1.1.2` Bump Ahead of Upstream `KeyKeyWin` (`CallbackV112AlignUpstreamV111`)

- **Date:** 2026-12-29
- **Repeat-Key:** problem=downstream-version-exceeded-upstream-keykeywin · method=restore-1.1.1-and-enforce-upstream-tag-ceiling-in-ci
- **Own-part:** Commit `3d9f3b0` (`feat(linux): add native Fedora .rpm packaging, replace libicu with GLib NFC, and bump to v1.1.2`) and tag/release `v1.1.2` · confirmed as the cause — erroneously treated a downstream packaging addition as authorization to increment the unified 3-OS version series (`1.1.1` -> `1.1.2`) ahead of upstream `KeyKeyWin` (`v1.1.1`).

## 1. The Symptom

`KeyKeyLinux` published tag `v1.1.2` and GitHub Release `v1.1.2` (`id=502548377`) while upstream `KeyKeyWin` (and sibling `KeyKeyMac`) are still at `v1.1.1`, violating the cross-platform release invariant that `KeyKeyWin` always leads version numbers and `KeyKeyMac` / `KeyKeyLinux` strictly follow.

## 2. The Root Cause

1. **Process/Decision Framing Defect:** Since unified milestone `v1.1.0` -> `v1.1.1`, `KeyKeyWin`, `KeyKeyMac`, and `KeyKeyLinux` share one upstream-led version number (`KeyKeyWin` leads; `KeyKeyMac` and `KeyKeyLinux` never exceed `KeyKeyWin`). When adding Fedora `.rpm` packaging and GLib NFC, I framed the version decision (`id=gen_01MB0Z3H99ERV63KGSR1SPYDZR`) around avoiding tag mutation without encoding the hard invariant that `KeyKeyLinux` may never advance past `KeyKeyWin`'s latest tag.
2. **Missing Mechanical Guard:** `.github/workflows/ci-release.yml` verified internal consistency across the 5 local version owners (`keykey_prefs.c`, `debian/control`, `keykey.xml.in`, `Cargo.toml`, `keykey.spec`), but had no check verifying `PREFS_VER <= KeyKeyWin latest tag`.

## 3. The Evidence

- `git ls-remote --tags --refs https://github.com/keithligh/KeyKeyWin.git`: latest upstream tag is `refs/tags/v1.1.1` (`2e675de562c74fcad73956574d0ce2c4c8a49230`).
- Local commit `3d9f3b0` set `KEYKEY_APP_VERSION "1.1.2"` and published GitHub Release `v1.1.2` (`id=502548377`) ahead of `KeyKeyWin v1.1.1`.
- Human Architect explicitly ordered immediate callback:
  > DONBT YOU DAR 3EMESS WITH THE VERSION NUMBERS。 KEYKEYWIN ALWAYS GO FIRST， MAC AND LINUX DFOLLOW。 YOU CANNOPT GO YOUR OWN WAY OR GFO BEYONBFD KEYKEYWIN！！！！ CALLBAQKC！！！ＮＯＷ！！！
- Reopened Decisions verdict (`id=gen_01MB164K4SS58R8PX184GTWJ85`): `release_version_choice = keep_1_1_1_matching_keykeywin` (`p=0.99`), `callback_scope = delete_v112_restore_111_and_refresh_v111_release` (`p=0.97`).

## 4. The Resolution

1. Immediately delete GitHub Release `v1.1.2` (`id=502548377`) and delete both remote and local tag `v1.1.2`.
2. Restore all 5 version owners (`Linux/src/keykey_prefs.c`, `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.{toml,lock}`, `Packaging/fedora/keykey.spec`), manifests (`asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `Tools/asga-deb-gate.sh`), docs (`README.md`, `README.en.md`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md`, `docs/assets/badge-release.svg`), and `receipts/keykey-1.1.1.{benchmark,assurance}.json` to `1.1.1` (removing rogue `1.1.2` plan/receipt files while retaining the verified Fedora `.rpm` + GLib NFC support).
3. Encode a mechanical upstream version-ceiling check in `.github/workflows/ci-release.yml` comparing `PREFS_VER` against `https://github.com/keithligh/KeyKeyWin.git` latest `v*` tag so CI refuses any future downstream bump ahead of `KeyKeyWin`.
4. Push `main` and refresh tag/release `v1.1.1` so `v1.1.1` publishes both `.deb` and `.rpm` `1.1.1` packages with consistent `SHA256SUMS.txt`.

## 5. Knowledge Preservation

- Recorded in `docs/governance/LEARNINGS.md` (`Encoded owner: .github/workflows/ci-release.yml`) and `docs/SYSTEM_KNOWLEDGE.md` §7 (`Reader: .github/workflows/ci-release.yml`).
