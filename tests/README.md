# Display tests

Run `sh tests/run.sh` from the repository root with a C++17 compiler.
Set `CXX` to select a compiler. No Arduino installation is needed.

The stubs record the bytes sent by the library and check the chip select
boundaries. The tests cover pin initialization and alternate wiring,
brightness limits, digits 0 through 9, repeated writes, offsets, 99999999,
power and clearing for display sizes from one to eight digits.
Failures identify the scenario and show the expected and actual pin or byte values.

These tests do not check electrical timing, board compatibility or the
physical display. To compile the demo with the Arduino AVR core installed:

```sh
arduino-cli compile --fqbn arduino:avr:uno --library "$PWD" examples/Digit7SegmentDemo
arduino-cli compile --fqbn arduino:avr:mega --library "$PWD" examples/Digit7SegmentDemo
```
