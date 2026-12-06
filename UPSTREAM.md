# StackChan EMO – clean baseline

Upstream: https://github.com/m5stack/StackChan  
Pinned source: 28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400 (firmware v1.6.2)

The firmware, mobile app, remote and server trees are identical to the official
upstream source at this commit. No audio, movement, provisioning or app changes.
The upstream WeCom workflow is kept under .github/upstream-workflows, inactive.

Our additions are this file, web-flasher/, and the build/deploy workflow.
GitHub Actions uses ESP-IDF v6.1 and upstream dependency fetching, publishes
one installer only after a successful build, and creates SHA-256 checksums.

Installer: https://mpuchara.github.io/StackChan_EMO/

The installer writes the ranges listed by ESP-IDF, with headers from its merged
binary; NVS is excluded. Do not select full erase; back up all 16 MB before
flashing. The separate manual merged image at offset 0 can overwrite NVS.
Factory binary equivalence and mobile pairing must be confirmed on hardware.

Previous main preserved at archive/pre-official-reset-20261206.
