# PNDR protocol and safety

PNDR separates loading a NAND page from reading the existing cache:

```text
identify → PAGE READ → wait OIP=0 → capture status → CACHE READ
→ validate length → transport CRC → export MAIN/OOB
```

Messages record protocol version, command, sequence, page, length, frequency,
B0/C0 status, transport CRC and data. `load_id` associates repeated cache reads
with one page load.

Transport CRC protects the USB message; it does not certify physical NAND data.
ECC status also does not replace independent comparison. Host tests use
synthetic data and never open a serial port.

The published firmware must remain read-only: no program, erase, unlock, OTP or
persistent-write commands.
