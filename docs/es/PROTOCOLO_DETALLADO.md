# PNDR: protocolo y seguridad

PNDR separa una carga de página NAND de la lectura de la caché. La secuencia
lógica es:

```text
identificar → PAGE READ → esperar OIP=0 → capturar estado → CACHE READ
→ validar longitud → CRC de transporte → exportar MAIN/OOB
```

El protocolo registra versión, comando, secuencia, página, longitud, frecuencia,
estados B0/C0, CRC de transporte y datos. El `load_id` permite distinguir
varias lecturas de caché de una misma carga.

El CRC de transporte protege el mensaje USB; no certifica los bytes físicos de
la NAND. C0/B0 tampoco sustituyen una comparación independiente. Las pruebas
del host usan datos sintéticos y no abren puertos seriales.

El firmware publicado no debe incorporar comandos de programa, borrado,
desbloqueo, OTP ni escritura persistente.
