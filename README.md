# Nokia Target SoC Simulator Environment
TSS - Nokia Target SoC simulator.

Read the instructions in this file to run the first example (`runtss config/ex1/ex1.tss`). It boots an example target machine and an example hardware model, and lets you test hardware transactions.

This repository is a reference implementation of a TSS project. It can be used as a starting point for new TSS projects and as a reference for how to use TSS. It includes example TSS models and configurations, and documentation of TSS concepts and usage.

## 1. General Information
This is a template for a TSS project.
It includes:
- CMake build system
- tss-core
  - libtssapi providing the TSS API for building models
  - tss-server for running TSS models
  - tss-initiator for initiating TSS transactions for testing
- tss-qemu for emulating an riscv64 machine
- Source code for example TSS models
- Example scripts and environment for running TSS
- Dockerfile for building a TSS base image with build dependencies

## 2. Getting the source

Clone this repository **with submodules**. A build needs populated `src/tss-core` and `ext/tss-qemu`.

```bash
git clone --recurse-submodules https://github.com/nokia/Nokia-Target-SoC-Simulator-Environment.git
cd Nokia-Target-SoC-Simulator-Environment
```

If you already cloned without submodules:

```bash
git submodule update --init --recursive
```

### Related repositories

| Repository | Role |
| --- | --- |
| [Nokia-Target-SoC-Simulator-Core](https://github.com/nokia/Nokia-Target-SoC-Simulator-Core) | Submodule `src/tss-core` — `libtssapi`, `tss-server`, tools |
| [Nokia-Target-SoC-Simulator-Qemu](https://github.com/nokia/Nokia-Target-SoC-Simulator-Qemu) | Submodule `ext/tss-qemu` — QEMU fork with TSS devices |

## 3. Requirements
### Essential build dependencies
- Git
- GCC 9.1.0 or later
- CMake 3.15 or later
- Python 3.11 or later
- Python venv support (python3-venv package on Ubuntu)
- libglib2.0-dev 2.66.0 or later
- Ninja

### Optional runtime dependencies
- xterm (only when running in a GUI environment; the models/QEMU consoles open in xterm windows)
- fontconfig (only for `tss-server --list_fonts`)

### For building the target (riscv64) applications
- riscv64-unknown-linux-gnu toolchain in `PATH` (if using `cmake/riscv64-linux-gnu.cmake` toolchain file)
- A personal toolchain file can be used for other toolchains as needed
- A buildroot toolchain file is also provided if a buildroot build tree is available
- The following packages can be installed on Ubuntu
  - gcc-riscv64-linux-gnu
  - g++-riscv64-linux-gnu

### OS images for running the examples
The `images/os/` directory is intentionally empty in this repository. To run the examples that boot Linux in QEMU (e.g. `config/ex1/ex1.tss`), you need to provide the OS images yourself. Place the following files in `images/os/` (the directory pointed to by the `TSS_OS_DIR` environment variable set by `setup-tss-env`):
- `TSS_Image` - riscv64 Linux kernel image
- `fw_jump.bin` - OpenSBI firmware (booted with `-bios`)
- `tss_rootfs.ext4` - ext4 root filesystem image

These images are not built by this repository. They can be built with buildroot (for the kernel and rootfs) and OpenSBI.

## 4. Build Instructions

### 4.1 Setup environment
Load the environment variables needed to build and run TSS locally:
```bash
source setup-tss-env
```
This script sets `TSS_INSTALL_DIR` to `install/`, among other environment variables used by the scripts. It prints the environment variables it sets.

### 4.2 Build
To build, use the `make-all.sh` script for a default build and install:
```bash
./make-all.sh
```

To install to a directory other than the one in the `TSS_INSTALL_DIR` environment variable, use the `--install-prefix` (`-p`) option:
```bash
./make-all.sh --install-prefix /path/to/install/dir
```

To build the provided target (riscv64) programs, use the `--toolchain-file` option to specify a CMake toolchain file for cross-compilation.
For example, to use the `riscv64-linux-gnu.cmake` toolchain file provided in the `cmake/`
directory:
```bash
./make-all.sh --toolchain-file cmake/riscv64-linux-gnu.cmake
```
This assumes that the `riscv64-linux-gnu-gcc` cross-compiler is installed in PATH. No sysroot is set with this toolchain file.
The guest programs are installed to the `dropbox/` directory, by default the one in the `TSS_DROPBOX_DIR` environment variable.

To change the default installation directory for the target applications, use the `--target-install-prefix` option:
```bash
./make-all.sh --toolchain-file cmake/riscv64-linux-gnu.cmake --target-install-prefix /path/to/target/install/dir
```

### 4.3 Troubleshooting

#### Subproject meson.build file missing error
If you encounter this error, something is wrong with the meson subprojects included with QEMU:
```
../../../../../ext/tss-qemu/meson.build:1232:10: ERROR: Subproject exists but has no meson.build file.
```
One solution is to purge the subprojects with meson.
If your system does not have a sufficient meson version, source the QEMU python venv first:
```bash
source build/native/ext/tss-qemu/pyvenv/bin/activate
```
The venv should have been created when you tried to build and it failed.

Then run the meson subproject purge command in the tss-qemu *source* directory:
```bash
cd ext/tss-qemu
meson subprojects purge --confirm
```

## 5. Running an example
There are example TSS configurations in `config/`. To run one, use the `runtss` script and pass the .tss configuration file as an argument:
```bash
runtss config/ex1/ex1.tss
```
**Note**: This example boots Linux in QEMU, so the OS images must be present in `images/os/` (see [Requirements](#3-requirements)). Without them, QEMU will fail to start.

If successful, you should see two xterm windows open, one for QEMU and one for the example 1 model. The QEMU window should boot into a Linux prompt. You can log in with username (and password) `root`. The terminal where you ran the command is the tss-server console. There you should see something like this:
```
[  0.008652][INFO    ][tssapi    ] Opening startup file config/ex1/ex1.tss
[  0.189549][INFO    ][ex1       ][39828 ] Model 'ex1' started with name 'ex1'
[  0.452828][INFO    ][tss-qemu  ][39831 ] Model 'qemu-system-riscv64' started with name 'tss-qemu'
[  1.191451][INFO    ][tssapi    ] List of TSS objects:
[  1.191491][INFO    ][tssapi    ]   0: TssServerProcess tss-server 0@0x74fbfae31260
[  1.191494][INFO    ][tssapi    ]   1: Generic unnamed 1@0x74fbfae314c8
[  1.191496][INFO    ][tssapi    ]   2: TssProcess ex1 2@0x74fbfae31730
[  1.191498][INFO    ][tssapi    ]   3: TssEndpoint ex1_registers 3@0x74fbfae31998
[  1.191499][INFO    ][tssapi    ]   4: TssProcess tss-qemu 4@0x74fbfae31c00
[  1.191511][INFO    ][tssapi    ]   Total objects: 5

? + <enter> = server command help

>
```

In TSS, `tss-server` is the central process that starts and manages the simulation. It reads the configuration from a .tss file, which specifies the models to start and their configurations. In this example, the `ex1.tss` file includes a QEMU instance and an example model `ex1`. To ensure cleanup when the server terminates unexpectedly, use the `runtss` wrapper script for `tss-server`.

**Note**: This works in an environment with support for xterm windows. If you are running in a headless environment (e.g. an SSH terminal), use the `ex1-background` configuration instead. For this there is a convenient script, `config/ex1-background/run.sh`, that starts the server and model in the background and runs only QEMU in the foreground:
```bash
./config/ex1-background/run.sh
```

## 6. Directory structure
```
├── build     - Common build directory
├── cmake     - Additional CMake files (e.g. toolchain files)
├── config    - TSS startup configurations
├── docs      - Documentation
├── dropbox   - QEMU <-> host shared directory
├── ext       - Non-CMake project sources (e.g. tss-qemu)
├── images    - Binary image files (e.g. Linux images). The os/ subdirectory is
│               empty by default; OS images must be provided by the user (see Requirements)
├── install   - Default project install prefix (can be changed) 
├── logs      - TSS runtime log files
├── scripts   - Misc scripts
└── src       - Main CMake project source files
```

## 7. Other documents

Documentation for `tss-core` and `tss-qemu` is located in their repositories under `docs/` and `tss-qemu-addons/docs` respectively.
There are symlinks to those documentation directories in this repository's `docs/` for easier access.

### Tutorials
Introduction to TSS concepts and a step-by-step guide to writing your own TSS model
- [Index of Tutorials](docs/tutorial/index.md)

### TSS Core Documentation
TSS core API and server documentation
- [Quick API Reference](docs/tss-core/quick-api-reference.md)
- [Startup](docs/tss-core/startup.md)
- [Specs](docs/tss-core/specs.md)

### TSS QEMU Documentation
TSS QEMU fork and devices documentation
- [TSS Bridge](docs/tss-qemu/tss-bridge.md)
- [TSS PCI Device](docs/tss-qemu/tss-pci-dev.md)
- [TSS SHM Backend](docs/tss-qemu/memory-backend-tss-shm.md)
- [TSS QEMU Endpoint](docs/tss-qemu/tss-qemu-endpoint.md)
- [TSS IRQ Backend](docs/tss-qemu/tss-irq-be.md)
- [Machine](docs/tss-qemu/machine.md)

### Example Models
Specification of included example models (not all are listed here; see `docs/models/` for more)
- [Example 1 Model](docs/models/ex1.md)
- [PCIe IRQ Demo Model](docs/models/pcie-irq.md)

### Example simulations
Guides for example TSS configurations (not all are listed here; see `docs/examples/` for more)
- [Example 1 in the background](docs/examples/ex1-background-example.md)
- [PCIe MMIO Example](docs/examples/pcie-mmio-example.md)
- [PCIe IRQ Example](docs/examples/pcie-irq-example.md)

## 8. License

Copyright (c) Nokia.

Nokia-authored content in **this** repository is licensed under the **GNU General Public License, version 2.0 only** (`GPL-2.0-only`). See [LICENSE](LICENSE), [LICENSE.md](LICENSE.md), and [COPYING](COPYING). Submodule trees (`src/tss-core`, `ext/tss-qemu`) are governed by their own licenses — see [LICENSE.md](LICENSE.md).
