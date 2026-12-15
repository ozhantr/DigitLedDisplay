# Display tests

Run `sh tests/run.sh` from the repository root with a C++17 compiler.
Set `CXX` to select a compiler. No Arduino installation is needed.

The stubs record the bytes sent by the library and check the chip select
boundaries. The tests cover initialization, brightness, number placement,
clearing, power and four- and eight-digit configurations.

These tests do not check electrical timing, board compatibility or the
physical display. To compile the demo with the Arduino AVR core installed:

```sh
arduino-cli compile --fqbn arduino:avr:uno --library "$PWD" examples/Digit7SegmentDemo
arduino-cli compile --fqbn arduino:avr:mega --library "$PWD" examples/Digit7SegmentDemo
```
