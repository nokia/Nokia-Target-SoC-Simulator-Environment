# Licensing

The [Nokia Target SoC Simulator Environment](https://github.com/nokia/Nokia-Target-SoC-Simulator-Environment) repository (component shorthand **tss-environment**) is a reference TSS project template. The shorthand names this repository component; `setup-tss-env` is the local shell setup script. **There is no single license for everything you build from this tree**, because it bundles Git submodules with their own terms.

The **full, unmodified license texts** are the only authoritative legal wording. They live under [`LICENSES/`](LICENSES/):

- [`LICENSES/GPL-2.0-only.txt`](LICENSES/GPL-2.0-only.txt)
- [`LICENSES/LGPL-2.1-only.txt`](LICENSES/LGPL-2.1-only.txt)

[`COPYING`](COPYING) is a copy of GPLv2 for compatibility with common expectations. This document is a guide only. It does not replace the files above.

**Copyright** (c) Nokia. See per-file notices in the source tree when present.

---

## 1. This repository (`GPL-2.0-only`)

Nokia-authored content in **this** repository (not in submodules) is licensed under the **GNU General Public License, version 2.0 only**.

That includes:

- Example TSS models under `src/models/`
- Optional guest/target programs under `src/target/`
- Configuration and helper scripts under `config/`, `scripts/`, and the repository root
- Tutorials and example documentation under `docs/tutorial/`, `docs/examples/`, and `docs/models/`
- Build metadata (`CMakeLists.txt`, `cmake/`, `Dockerfile`, and related files) for this template

- **License text**: [`LICENSES/GPL-2.0-only.txt`](LICENSES/GPL-2.0-only.txt), [`COPYING`](COPYING)
- **SPDX Identifier**: `GPL-2.0-only`

---

## 2. Submodules

Initialize submodules before you build (`git clone --recurse-submodules`). Each submodule has its own license documentation.

### `src/tss-core` — Nokia Target SoC Simulator Core

- **Repository**: [Nokia-Target-SoC-Simulator-Core](https://github.com/nokia/Nokia-Target-SoC-Simulator-Core)
- **Summary**: `libtssapi` is **LGPL-2.1-only**; server binaries, tools, and tests are **GPL-2.0-only**.
- **Details**: [`src/tss-core/LICENSE.md`](src/tss-core/LICENSE.md) after submodule checkout.

### `ext/tss-qemu` — Nokia Target SoC Simulator QEMU

- **Repository**: [Nokia-Target-SoC-Simulator-Qemu](https://github.com/nokia/Nokia-Target-SoC-Simulator-Qemu)
- **Summary**: Upstream QEMU is **GPL-2.0-or-later**; Nokia additions under `tss-qemu-addons/` are **GPL-2.0-only**.
- **Details**: [`ext/tss-qemu/README.md`](ext/tss-qemu/README.md) and [`ext/tss-qemu/LICENSE`](ext/tss-qemu/LICENSE) after submodule checkout.

Symlinks under `docs/tss-core` and `docs/tss-qemu` point at documentation inside those submodules.

---

## 3. Distributing binaries (including Docker images)

If you distribute **prebuilt binaries** that include components from this project or its submodules (for example a container image with `tss-server`, QEMU, or `libtssapi`), you must comply with the license of each component you ship.

- **GPL components**: Provide corresponding source (or a valid written offer) under GPLv2 terms.
- **`libtssapi` (LGPL)**: Conspicuously include [`LICENSES/LGPL-2.1-only.txt`](LICENSES/LGPL-2.1-only.txt) and allow users to relink against a modified library, as required by LGPL v2.1.

This repository does **not** ship Linux kernel or root filesystem images in `images/os/`; any OS images you add locally remain your responsibility to license and distribute.

---

## Summary

| Part | Location | License | SPDX |
| :--- | :--- | :--- | :--- |
| **TSS environment template** | This repo (excluding submodules) | GPL v2.0 only | `GPL-2.0-only` |
| **TSS core** | Submodule `src/tss-core` | LGPL v2.1 (`libtssapi`) + GPL v2.0 (server, tools, tests) | See submodule |
| **TSS QEMU fork** | Submodule `ext/tss-qemu` | GPL v2.0 or later (QEMU) + GPL v2.0 only (addons) | See submodule |