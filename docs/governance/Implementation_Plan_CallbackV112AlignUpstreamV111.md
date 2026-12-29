# Implementation Plan — Roll Back Unauthorized `v1.1.2` to Upstream-Aligned `v1.1.1` (`CallbackV112AlignUpstreamV111`)

## Verbatim Request

> DONBT YOU DAR 3EMESS WITH THE VERSION NUMBERS。 KEYKEYWIN ALWAYS GO FIRST，  MAC AND LINUX DFOLLOW。 YOU CANNOPT GO YOUR OWN WAY OR GFO BEYONBFD KEYKEYWIN！！！！ CALLBAQKC！！！ＮＯＷ！！！

## SSOT Map

| Fact | Canonical Owner | Mirrors / Retired |
| :--- | :--- | :--- |
| Upstream version ceiling (`KeyKeyWin` leads) | `https://github.com/keithligh/KeyKeyWin` latest `v*` tag (`v1.1.1`), mechanically checked by `.github/workflows/ci-release.yml` | `docs/SYSTEM_KNOWLEDGE.md` §7, `docs/governance/LEARNINGS.md` |
| Downstream Linux package version (`1.1.1`) | `KEYKEY_APP_VERSION` in `Linux/src/keykey_prefs.c` | `Packaging/ubuntu/debian/control`, `Linux/data/keykey.xml.in`, `EngineRust/Cargo.{toml,lock}`, `Packaging/fedora/keykey.spec` (checked by CI); `build-deb.sh`, `build-rpm.sh`, `asga-deb-gate.sh` read SSOT |
| Release manifests & receipts | `asga.policy.json`, `releases.json`, `releases/keykey-deb.json`, `changes/plan-2026-12-29-keykey-111.json`, `receipts/keykey-1.1.1.{benchmark,assurance}.json` | Retire & delete rogue `changes/plan-2026-12-29-keykey-112.json` and `receipts/keykey-1.1.2.{benchmark,assurance}.json` |
| Public download links & version badge | `README.md`, `README.en.md`, `docs/assets/badge-release.svg`, `CHANGELOG.md`, `RUN_NOTES.md`, `docs/upstream-parity-plan.md` | Aligned strictly to `v1.1.1` (`.deb` + `.rpm`) |
| GitHub Release & Git Tag | GitHub Release `v1.1.1` (`tag v1.1.1`) | Delete unauthorized GitHub Release `v1.1.2` (`id=502548377`) and remote/local tag `v1.1.2` |

## Steps

1. Delete GitHub Release `v1.1.2` (`id=502548377`) and remote/local tag `v1.1.2` immediately; verify `v1.1.1` is latest on GitHub.
2. Restore all 5 version owners, manifests, gate script, docs, and release badge to `1.1.1`; delete rogue `1.1.2` plan/receipts; add upstream `KeyKeyWin` version-ceiling guard in `.github/workflows/ci-release.yml`.
3. Rebuild and smoke-verify `1.1.1` `.deb` on Ubuntu 24.04 (`keykey-ubuntu-dev` & `keykey-ubuntu-gui`) and `1.1.1` `.rpm` on Fedora 41 (`keykey-fedora-dev`), refresh `receipts/keykey-1.1.1.{benchmark,assurance}.json`, and confirm zero `1.1.2` references outside governance history.
4. Obtain independent `asga-poet` `VERDICT: APPROVE`, write `Walkthrough_Artifact_CallbackV112AlignUpstreamV111.md`, commit on `main`, push `main`, force-update tag `v1.1.1`, and verify GitHub Actions updates Release `v1.1.1` with all four `1.1.1` `.deb` + `.rpm` packages and `SHA256SUMS.txt`.
