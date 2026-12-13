# Build

Install the Pico SDK separately and use a compatible CMake generator. The SDK,
`build/` directories and UF2 files are intentionally omitted.

```powershell
cmake -S . -B build -DPICO_SDK_PATH=$env:PICO_SDK_PATH
cmake --build build
```

Inspect and verify generated firmware before loading it. Physical Pico access
and NAND reads are outside the automated repository tests.
