# Prebuilt firmware

The repository may include compiled UF2 files for manual testing. Each file
must retain its SHA-256 and build variant. Verify the digest before loading and
confirm that the build matches the target hardware.

UF2 loading is never automatic. This project is read-only and the UF2 contains
neither a NAND acquisition nor Huawei firmware. Physical tests require a
separate controlled procedure.

Published digests are recorded in `firmware/FIRMWARE_MANIFEST.json`. Start a
diagnostic build with identification and register checks; do not begin a full
NAND read automatically.
