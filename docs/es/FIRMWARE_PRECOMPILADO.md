# Firmware precompilado

El repositorio puede incluir UF2 compilados para facilitar pruebas manuales.
Cada archivo debe conservar su SHA-256 y variante de construcción. Verifica el
hash antes de cargarlo y confirma que corresponde al hardware objetivo.

La carga del UF2 nunca es automática. Este proyecto es read-only y el UF2 no
contiene una adquisición NAND ni firmware Huawei. Una vez cargado, las pruebas
físicas deben seguir un procedimiento controlado y separado de las pruebas host.

Los hashes publicados están en `firmware/FIRMWARE_MANIFEST.json`. La variante
diagnóstica debe probarse primero con identificación y lectura de registros;
no se debe iniciar una lectura completa automáticamente.
