<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Example 1 Model with Time Synchronization
This model is identical to the ex1 model, except that it uses TSS time synchronization to simulate time instead of busy looping.
See the [Example 1 Model](ex1.md) for more details about the model itself.

## Time Synchronization
When a calculation is started, the model checks the current TSS time and schedules completion of the multiplication operation at
`startTime + (100 * b)` picoseconds, where `b` is the second operand (the number of calculation cycles).
The model then blocks until the TSS server reaches the scheduled time, at which point the multiplication is completed and the result becomes available.

## Example
See [Example 1 time synchronization example](../examples/ex1-timesync-example.md) for an example run using this model.
