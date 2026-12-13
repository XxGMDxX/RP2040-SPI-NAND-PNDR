# Build and test

The firmware build requires Pico SDK supplied separately by the operator. The
repository intentionally omits SDK copies, build directories and UF2 files.
Host tests use synthetic protocol data and do not access a serial port.
