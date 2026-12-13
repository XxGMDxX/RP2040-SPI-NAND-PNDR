# Compilación

Se necesita Pico SDK instalado aparte y un generador CMake compatible. El SDK,
los directorios `build/` y los UF2 no se distribuyen.

Ejemplo conceptual desde `firmware/`:

```powershell
cmake -S . -B build -DPICO_SDK_PATH=$env:PICO_SDK_PATH
cmake --build build
```

Verifica el firmware generado antes de cargarlo. La carga a una Pico y las
lecturas físicas quedan fuera de las pruebas automáticas del repositorio.
