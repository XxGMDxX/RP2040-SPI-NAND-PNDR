# RP2040 SPI-NAND PNDR

Read-only diagnostic firmware and host tools for a Raspberry Pi Pico SPI-NAND
reader. The tree contains PNDR protocol code, synthetic/offline tests and
build notes. It does not include NAND dumps or Huawei firmware.

The firmware must not be used to write, erase, unlock or alter NAND. Verify
voltage levels, pinout and the exact chip before any physical experiment.

See [README.es.md](README.es.md), `docs/en/` and `docs/es/`.
