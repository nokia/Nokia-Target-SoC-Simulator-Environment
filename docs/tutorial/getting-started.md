<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Getting Started with TSS

Getting started with TSS is fairly simple: in this template repository, you set up the environment and build the base TSS components. The template is just a "skeleton" for a project, so you will need to modify and expand it to suit your project's needs.

## Build & Install
Follow the installation process described in [README.md](../../README.md#3-build-instructions) to set up the environment and build the TSS components. For your first build, you can use the convenience script `make-all.sh`.

## Run
Run Example 1 with:
```bash
# setup environment if not done yet
source setup-tss-env
runtss config/ex1/ex1.tss
```

**Note**: this example boots Linux in QEMU. The OS images are not included in the repository; you need to provide them in `images/os/` first (see the [README requirements](../../README.md#os-images-for-running-the-examples)).

The configuration is defined in the `ex1.tss` [startup](../tss-core/startup.md) file. You can find more example configurations in the `config/` directory. All compiled binaries are installed in the `install/bin` directory and are also appended to your PATH when you source the `setup-tss-env` script. This includes QEMU and the models.

Next, you can try writing the ex1 model yourself from scratch by following [Writing the First TSS Model](writing-first-tss-model.md).
