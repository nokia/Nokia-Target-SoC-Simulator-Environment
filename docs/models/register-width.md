<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Register Width Model

A demonstration model showing how to configure TSS endpoint transaction size restrictions.
It contains two registers with different transaction size requirements, illustrating both enforced and flexible width handling.
The model creates two endpoints, each with a different transaction size policy.

## Configuration

Use `epbases=<addressSpace>:<baseAddress>:<sizeBytes>` to configure the model's memory-mapped I/O region.
This creates two endpoints, one for each register, starting from `baseAddress`.

```bash
register-width epbases=0:0x18000000:0x10
```

## Registers

The model has two 64-bit registers with different transaction size policies:

| Offset | Name      | Transaction Sizes | Enforcement | Description                              |
|--------|-------------------|-------------------|-------------|-----------------------------------------|
| 0x00   | reg64_32_enforced | 64-bit, 32-bit   | Enforced    | Only accepts 64-bit and 32-bit accesses |
| 0x08   | reg8_flexible     | 8-bit             | Not enforced| Configured for 8-bit but accepts any    |

## Transaction Size Behavior

### Register 1 (reg64_32_enforced)
- **Accepted sizes**: 64-bit and 32-bit
- **Actual behavior**: If the transaction size is neither 64-bit nor 32-bit, the transaction is not posted
- **Endpoint flags**: `TSS_ENDPOINT_ENFORCE_SIZES` is set

### Register 2 (reg8_flexible)
- **Accepted sizes**: 8-bit
- **Actual behavior**: Transactions of any size are accepted, but a warning is logged for sizes other than 8-bit
- **Endpoint flags**: No `TSS_ENDPOINT_ENFORCE_SIZES` flag

## Initial Values
- `reg64_32_enforced`: `0xDEADBEEFCAFEBABE`
- `reg8_flexible`: `0x123456789ABCDEF0`

## Example
See [Register Width Testing Example](../examples/register-width-example.md) for a complete example with QEMU and Linux.
