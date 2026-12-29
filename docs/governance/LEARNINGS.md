# Project Learnings

## Upstream `KeyKeyWin` Always Leads the Unified Version Number

- **Applies when:** Packaging, releasing, or modifying downstream `KeyKeyLinux` (or `KeyKeyMac`) between upstream `KeyKeyWin` releases.
- **Wrong approach:** Bumping `KeyKeyLinux` to a new version (`1.1.2`) ahead of upstream `KeyKeyWin` (`v1.1.1`) for a Linux-only packaging addition (Fedora `.rpm` + GLib NFC).
- **Evidence:** Commit `3d9f3b0` published GitHub Release `v1.1.2` while `https://github.com/keithligh/KeyKeyWin` was at `v1.1.1`, violating the 3-OS version alignment rule and requiring immediate release/tag callback (`Reasoning_Artifact_CallbackV112AlignUpstreamV111.md`).
- **Proven correction:** Keep `KeyKeyLinux` strictly at `<=` upstream `KeyKeyWin`'s latest `v*` tag (`1.1.1`), refresh the current upstream-aligned release tag when shipping downstream packaging updates, and enforce the ceiling mechanically in CI.
- **Reusable rule:** Never increment `KeyKeyLinux`'s version number beyond upstream `KeyKeyWin`'s latest release tag; `KeyKeyWin` always leads, `KeyKeyMac` and `KeyKeyLinux` strictly follow.
- **Encoded owner:** `.github/workflows/ci-release.yml`
