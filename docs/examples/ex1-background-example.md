<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Background Example

This example runs the Example 1 model and QEMU without xterm windows. The model and `tss-server` run in the background with output going to log files, while QEMU runs in the foreground for interactive use. This is useful in headless or SSH environments where xterm windows are not available.

## Files

- [bg.tss](../../config/ex1-background/bg.tss) — TSS startup script
- [ex1-qemu.sh](../../config/ex1/ex1-qemu.sh) — QEMU launch script for the Example 1 model
- [run.sh](../../config/ex1-background/run.sh) — Full configuration launch script

### bg.tss Explained

```
BG_MODEL ex1 epbases=0:0x17000000:0x1000 2>&1 $TSS_LOG_DIR/ex1.log
```

- `BG_MODEL` starts the model as a background process instead of in an xterm window (`XTERM_MODEL`). The server still waits for the model to initialize before continuing.
- `ex1` is the [Example 1](../models/ex1.md) model.
- `epbases=0:0x17000000:0x1000` maps the model endpoint to address space 0, base address `0x17000000`, size `0x1000`. This must match the `tss-bridge` device in the QEMU script.
- `2>&1 $TSS_LOG_DIR/ex1.log` redirects model output to a log file.

QEMU is intentionally **not** in the `.tss` file — `run.sh` starts it separately so it can run in the foreground.

## run.sh Explained

```bash
runtss $TSS_CONFIG_DIR/ex1-background/bg.tss -b -l $TSS_LOG_DIR/bg-server.log
$TSS_CONFIG_DIR/ex1/ex1-qemu.sh
pkill -u $(whoami) -f "tss-server"
```

1. Starts `tss-server` in the background (`-b`) with logs going to a file (`-l`). The server processes `bg.tss` and launches the model.
2. Starts QEMU in the foreground, giving you an interactive Linux console.
3. When QEMU exits, kills `tss-server`.

## Running

```bash
source setup-tss-env
$TSS_CONFIG_DIR/ex1-background/run.sh
```

Once Linux boots, interact with the model:
```bash
devmem 0x17000010 64 100    # a = 100
devmem 0x17000018 64 50     # b = 50
devmem 0x17000028 64 1      # start multiplication
devmem 0x17000020 64        # read result = 5000 (0x1388)
```

## Logs

- `tss-server`: `$TSS_LOG_DIR/bg-server.log`
- ex1 model: `$TSS_LOG_DIR/ex1.log`
