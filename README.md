# RP2040 SPI-NAND PNDR

PNDR is a read-only diagnostic reader developed around a Raspberry Pi Pico
RP2040. It was designed to compare SPI-NAND acquisitions while keeping the
reader implementation separate from a Serprog reference implementation. The
public tree contains the C firmware, Windows/Python host tools, protocol notes,
build configuration and offline tests.

The protocol separates `LOAD_PAGE` from `CACHE_READ`. A page load selects a
physical NAND page and waits for the operation to finish. Cache reads then
request MAIN, OOB or windows from the already loaded cache. Responses carry a
protocol version, command, sequence, physical page, length, effective SPI
frequency, B0/C0 status, a transport CRC and the returned bytes. A `load_id`
associates repeated cache reads with the same page load.

The design supports two diagnostic read engines: fragmented SPI transfers and
a continuous cache transfer. Window and repeated-read tests help distinguish
column addressing, chip-select, buffer and transfer problems. The host computes
SHA-256 and compares captures byte by byte. A transport CRC detects damaged USB
messages; it does not certify NAND integrity. NAND ECC status is recorded as
metadata and must be interpreted with the chip documentation and independent
reads.

The associated investigation used conservative SPI settings and examined MAIN
and OOB separately. It observed stable MAIN data in a control page while OOB
parity bytes varied between independent page loads. This behavior is documented
as an observation, not as proof that either acquisition is physically correct.

## Safety boundary

The firmware and host are intended for read-only diagnostics. Do not add or
enable program, erase, unlock, OTP or persistent configuration commands. Verify
the exact NAND, voltage levels, wiring and pinout before any physical test. The
repository contains no UF2 files, NAND captures, Huawei firmware or private
device data.

## Build and test

Install Pico SDK separately and follow `docs/en/BUILD.md` or
`docs/es/COMPILACION.md`. Host tests use synthetic data and do not open a serial
port.

```powershell
py -3 -m unittest discover -s tests -p "test_*.py" -q
```

See [README.es.md](README.es.md), the bilingual protocol documentation and
[LICENSE_STATUS.md](LICENSE_STATUS.md).
