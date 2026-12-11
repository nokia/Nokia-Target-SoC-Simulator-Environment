#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

# Immutable default variables
DEFAULT_BUILD_DIR="$SCRIPT_DIR/build"
DEFAULT_BUILD_TYPE="Release"
DEFAULT_INSTALL_PREFIX="$TSS_INSTALL_DIR"
DEFAULT_TARGET_INSTALL_PREFIX="$TSS_DROPBOX_DIR"
DEFAULT_QEMU_TARGET="riscv64-softmmu"


show_help() {
    echo "Usage: make-all.sh [options]"
    echo
    echo "Options:"
    echo "  -h, --help                      Show this help message and exit"
    echo "  -b, --build-dir DIR             Specify the build directory (default: $DEFAULT_BUILD_DIR)"
    echo "  -t, --build-type TYPE           Specify the build type (default: $DEFAULT_BUILD_TYPE)"
    echo "  -p, --install-prefix DIR        Specify the installation prefix (default: $DEFAULT_INSTALL_PREFIX)"
    echo "  -c, --clean-build               Clean the build directory before building.
                                  If build-dir is specified, that directory will be cleaned.
                                  Otherwise, the default build directory will be cleaned."
    echo "  --target-install-prefix DIR     Specify the target apps installation prefix (default: $DEFAULT_TARGET_INSTALL_PREFIX)"
    echo "  --toolchain-file FILE           Specify CMake toolchain file for cross-compilation of target apps"
    echo "  --skip-qemu                     Skip building QEMU"
    echo
}

# Initialize working variables from defaults
BUILD_DIR="$DEFAULT_BUILD_DIR"
BUILD_TYPE="$DEFAULT_BUILD_TYPE"
INSTALL_PREFIX="$DEFAULT_INSTALL_PREFIX"
TARGET_INSTALL_PREFIX="$DEFAULT_TARGET_INSTALL_PREFIX"
QEMU_TARGET="$DEFAULT_QEMU_TARGET"

# Flags
BUILD_QEMU=true
TOOLCHAIN_FILE=""
CLEAN_BUILD=false

# Parse command-line arguments
while [[ $# -gt 0 ]]; do
    case "$1" in
        -h|--help)
            show_help
            exit 0
            ;;
        -b|--build-dir)
            BUILD_DIR=$(realpath "$2")
            shift 2
            ;;
        -t|--build-type)
            BUILD_TYPE="$2"
            shift 2
            ;;
        -p|--install-prefix)
            INSTALL_PREFIX=$(realpath "$2")
            shift 2
            ;;
        -c|--clean-build)
            CLEAN_BUILD=true
            shift 1
            ;;
        --skip-qemu)
            BUILD_QEMU=false
            shift 1
            ;;
        --toolchain-file)
            TOOLCHAIN_FILE=$(realpath "$2")
            shift 2
            ;;
        --target-install-prefix)
            TARGET_INSTALL_PREFIX=$(realpath "$2")
            shift 2
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

if [ "$TSS_SETUP_DONE" != "1" ]; then
    echo "ERROR: TSS environment is not set up. Please source setup-tss-env first."
    exit 1
fi

# Perform folder deletion after parameter parsing
if [ "$CLEAN_BUILD" = true ]; then
    if [ -d "$BUILD_DIR" ]; then
        echo "Cleaning build directory: $BUILD_DIR"
        rm -rf "$BUILD_DIR"
    else
        echo "Build directory does not exist, nothing to clean: $BUILD_DIR"
    fi
fi

pushd "$TSS_ROOT_DIR"

NATIVE_BUILD_DIR=$BUILD_DIR/native
TARGET_BUILD_DIR=$BUILD_DIR/target

# Build CMake project
cmake -B "$NATIVE_BUILD_DIR" \
      -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX"
cmake --build "$NATIVE_BUILD_DIR" -j$(nproc)
cmake --install "$NATIVE_BUILD_DIR"


# Build external projects
if [ "$BUILD_QEMU" = true ]; then
    mkdir -p "$NATIVE_BUILD_DIR/ext"
    $SCRIPT_DIR/ext/tss-qemu/make-qemu.sh \
        --build-dir "$NATIVE_BUILD_DIR/ext/tss-qemu" \
        --install-prefix "$INSTALL_PREFIX" \
        --tss-core-install "$INSTALL_PREFIX" \
        --build-type "$BUILD_TYPE" \
        --target-list "$QEMU_TARGET" 
fi

# Build target apps if toolchain provided
if [ ! -z "$TOOLCHAIN_FILE" ]; then
    cmake -B $TARGET_BUILD_DIR \
          -DBUILD_TARGET_APPS=ON \
          -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
          -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN_FILE" \
          -DCMAKE_INSTALL_PREFIX="$TARGET_INSTALL_PREFIX"
    cmake --build $TARGET_BUILD_DIR -j$(nproc)
    cmake --install $TARGET_BUILD_DIR

    cp -r $TSS_SCRIPT_DIR/target/* "$TARGET_INSTALL_PREFIX"/
fi

popd

echo
echo "------------- TSS build and install successful -------------"
echo
