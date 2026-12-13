# PNDR SPI-NAND para RP2040

PNDR es un lector de diagnóstico de solo lectura desarrollado alrededor de una
Raspberry Pi Pico RP2040. Fue diseñado para comparar lecturas SPI-NAND y
mantener la implementación del lector separada de una referencia Serprog. El
árbol público contiene firmware C, herramientas host Python/Windows, protocolo,
configuración de compilación y pruebas offline.

El protocolo separa `LOAD_PAGE` de `CACHE_READ`. La carga selecciona una página
física y espera a que termine; después se puede leer MAIN, OOB o ventanas desde
la caché existente. Las respuestas incluyen versión, comando, secuencia, página,
longitud, frecuencia SPI efectiva, estado B0/C0, CRC de transporte y bytes. El
`load_id` relaciona varias lecturas de caché con una misma carga.

Existen dos motores de diagnóstico: transferencias SPI fragmentadas y una
transferencia continua de caché. Las pruebas de ventanas y repeticiones ayudan
a separar problemas de columna, chip-select, buffers y transporte. El host
calcula SHA-256 y compara capturas byte a byte. El CRC detecta daños del mensaje
USB, pero no certifica la integridad física de la NAND. El estado ECC se registra
como metadato y debe interpretarse junto con la documentación del chip y otras
lecturas independientes.

En la investigación asociada se usaron frecuencias conservadoras y se separaron
MAIN y OOB. Se observó MAIN estable en una página de control mientras variaban
bytes de paridad OOB entre cargas independientes. Es una observación, no una
prueba de que una adquisición concreta sea físicamente correcta.

## Límite de seguridad

El firmware y el host están destinados al diagnóstico de solo lectura. No deben
añadirse comandos de programa, borrado, desbloqueo, OTP ni configuración
persistente. Verifica memoria, alimentación, cableado y pinout antes de una
prueba física. El repositorio no contiene UF2, capturas NAND, firmware Huawei ni
datos privados.

## Compilación y pruebas

Instala Pico SDK por separado y sigue `docs/en/BUILD.md` o
`docs/es/COMPILACION.md`. Las pruebas host usan datos sintéticos y no abren el
puerto serial.

```powershell
py -3 -m unittest discover -s tests -p "test_*.py" -q
```

Consulta [README.md](README.md), la documentación bilingüe y
[LICENSE_STATUS.md](LICENSE_STATUS.md).

## UF2 precompilados

El repositorio incluye tres artefactos compilados localmente en
`firmware/releases/`. Se ofrecen para inspección o carga manual; esta
publicación no programó ningún dispositivo.

| Archivo | Tamaño | SHA-256 |
|---|---:|---|
| `pndr-direct-build-direct.uf2` | 50.176 | `d5c8566e73c286a16b57111ffbe9741599bb14bcb43822c6d1ab48ad018c307f` |
| `pndr-direct-build-arm2.uf2` | 50.176 | `f1674aa124e763e16af20b1f44270f53a268a6f39f5187fb12be28cc3bf452bd` |
| `pndr-diagnostic.uf2` | 53.248 | `cfa9d743d2b6ad5862a328cc0dcb1f5aac1e5b0567380f9c81c9486c6b3d0f5c` |

Usa `firmware/FIRMWARE_MANIFEST.json` para verificar los hashes. La variante
diagnóstica corresponde al desarrollo PNDR v2; después de cargarla hay que
verificar la respuesta del protocolo y conservar el firmware anterior para
recuperación.
