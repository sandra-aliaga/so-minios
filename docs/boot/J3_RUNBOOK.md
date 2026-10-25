# J3: reproducir el primer hito del kernel

## Alcance y condición de aceptación

Este procedimiento reproduce arranque Limine, memoria propia, tareas de kernel RR,
entrada aislada a usuario y observación B4. La base comprobada es `9daedc4` (PR #33),
con A4 y B4 integradas. No hay cambios funcionales en J3.

J3 requiere que otra integrante ejecute el procedimiento sin contexto privado y registre
su evidencia. Una ejecución del agente, una prueba host o CI no cumple ese criterio.
No marcar J3 Done hasta recibir y revisar esa reproducción.

## Clon y herramientas

Preparar las dependencias de [SETUP.md](../SETUP.md) en Linux x86-64 o WSL2. Se requiere
QEMU >= 9, OVMF y acceso de red para descargar Limine y herramientas Python. No reutilizar
un directorio build ni copiar la caché Limine de otro clon en la primera reproducción.

```sh
git clone https://github.com/sandra-aliaga/so-minios.git minios-j3
cd minios-j3
git status --short
git rev-parse HEAD
```

Usar una carpeta nueva disponible. Registrar la revisión real del clon; si se reproducen
cambios posteriores al hito, indicar cuáles. Para repetir exactamente el código registrado
puede seleccionarse `git switch --detach 9daedc4`; el runbook J3 se añadió después de esa
base y debe consultarse desde su revisión documental.

Los paquetes de la distribución pueden traer versiones de formato diferentes de CI.
Esta alternativa instala las versiones fijadas dentro de un directorio ignorado, sin
activar entornos ni sustituir herramientas globales (Bash y fish):

```sh
python3 -m venv build/ci-tools
build/ci-tools/bin/python -m pip install clang-format==22.1.8 ruff==0.16.4
build/ci-tools/bin/clang-format --version
build/ci-tools/bin/ruff --version
```

En Ubuntu, `python3-venv` debe estar instalado. `clang-tidy` sigue siendo el de la
distribución; CI usa clang-tidy 18. Registrar su versión y las de GCC, CMake, Python,
QEMU y prek. Este entorno Python solo fija formato/análisis de scripts, no el compilador
del kernel ni el firmware.

## Regresión completa

Ejecutar desde la raíz. Cada comando debe terminar con código cero antes de continuar:

```sh
make hooks
make CLANG_FORMAT=build/ci-tools/bin/clang-format RUFF=build/ci-tools/bin/ruff format-check
make test
make RUFF=build/ci-tools/bin/ruff lint
env CLANG_FORMAT=build/ci-tools/bin/clang-format RUFF=build/ci-tools/bin/ruff prek run --all-files
git status --short
```

`make test` construye `host_checks`, ejecuta nueve suites host, comprueba el ELF y recorre
las doce variantes QEMU. El runner cierra cada VM al observar sus marcadores o al vencer
el timeout; cada variante inicia con variables OVMF nuevas. `make lint` añade Ruff y
clang-tidy a la comprobación host. Los hooks verifican formato, contratos y ELF; no
sustituyen QEMU. No ejecutar `make format` para ocultar diferencias durante reproducción:
registrar el fallo, comprobar versiones y resolver su causa.

La primera ejecución descarga el archivo definido en `boot/limine/artifacts.json` y
comprueba su SHA256 antes de usar BOOTX64.EFI. Una descarga o preparación incompleta no
acredita arranque. Las rutas OVMF se detectan en `scripts/qemu.py`; si no existen, indicar
juntas `MINIOS_OVMF_CODE` y `MINIOS_OVMF_VARS`, con una pareja compatible instalada.
No copiar firmware o rutas privadas de otra máquina.

## Qué debe comprobarse

| Recorrido | Evidencia esperada |
|---|---|
| normal | BSS, BootInfo, IRQ, cambio CR3/pila, permisos, recuperación/sobrescritura de memoria del loader, asignador y diez ticks |
| context | Dos pilas, 16 turnos y 18 despachos; registros, IF/DF y retorno correctos |
| cooperative | Dos tareas, ocho turnos, bloqueo/despertar, idle y dos terminaciones |
| preemptive | Tarea sin yield interrumpida por timer, registros preservados y dos terminaciones |
| user_mode | CPL 3, int 0x80, registros/flags y siete fallos de usuario recuperados |
| observe | Ocho capturas reales, cinco despachos, bloqueo/despertar, página asignada/devuelta y errores controlados |
| bad_magic / bad_map | Rechazo del contrato; no aparece MINIOS_BOOT_OK |
| exception / protection / nmi / page_fault | Fallos deliberados: vectores 6/13/2/14 y diagnóstico fatal esperado |

Los textos exactos exigidos por la regresión están versionados en `scripts/smoke-qemu.py`.
Un diagnóstico fatal en las variantes negativas es el resultado esperado, no un fallo
inesperado de la demo normal. NMI se provoca por vector software; no acredita una NMI
física ni prueba de doble fallo. B4 documenta sus unidades y baseline en
[B4_OBSERVATION.md](../experiments/B4_OBSERVATION.md).

## Imagen y artefactos

Los doce recorridos ya construyen y arrancan carpetas EFI independientes. Para generar
también la carpeta normal de uso manual:

```sh
make image
```

Se esperan `build/esp/EFI/BOOT/BOOTX64.EFI`, `limine.conf` en esa misma carpeta y
`build/esp/boot/kernel.elf`. `make run` arranca la variante normal y queda detenido después
de la demo; salir de QEMU desde la terminal con Ctrl+C. No es una ISO ni un instalador.
`make debug` ofrece GDB, pero una sesión interactiva GDB no forma parte de la evidencia J3.

Conservar los originales locales en `build/Testing/Temporary/` y
`build/smoke/<variante>/serial.log`. Se pueden compartir fuera de Git; no versionar logs,
ELF, firmware, carpetas EFI ni cachés. El workflow CI conserva sus propios logs durante
siete días. Registrar el resultado del job y del commit comprobado: un artefacto parcial
no demuestra que haya pasado la regresión.

## Registro automatizado disponible

El 2026-10-24 (America/Lima) se clonó GitHub en un directorio nuevo, en la misma máquina
de desarrollo, y se comprobó `9daedc4` sin builds ni caché Limine heredados. Entorno:
Arch Linux x86-64, GCC 16.2.1, CMake 4.4.4, Python 3.14.8, QEMU 11.1.2, prek 0.5.3 y
clang-tidy 23.1.1. Formato fijado a clang-format 22.1.8 y Ruff 0.16.4 en `build/ci-tools`.
OVMF detectado: `/usr/share/edk2/x64/OVMF_CODE.4m.fd` y `OVMF_VARS.4m.fd` del mismo directorio.

`make test` pasó nueve suites host, ELF y doce recorridos; sus logs muestran
MINIOS_MEMORY_SWITCH_OK, MINIOS_BOOT_MEMORY_RECLAIM_OK, MINIOS_SCHED_COOP_OK,
MINIOS_PREEMPT_OK, MINIOS_USER_CALL_OK y MINIOS_OBSERVE_OK en las variantes correspondientes.
Los contadores B4 coinciden con su oráculo; los valores absolutos de páginas y ticks no
son resultados universales de rendimiento. Pasaron formato fijado a CI, Ruff/clang-tidy,
ambos hooks con las mismas versiones de formato y `make image`. Se verificaron los tres
archivos esperados de la carpeta EFI. Los checks remotos de esta rama se consultan en su PR.

Esto acredita reproducción automatizada en un clon limpio de la misma máquina. No es
una segunda integrante ni demuestra instalación desde cero de Arch, Ubuntu o Windows.
La reproducción histórica WSL2 de PR #28 cubría siete recorridos; no acredita los doce
actuales. Los checks remotos del hito están en la PR #33, ambos aprobados tras reintentar
la instalación del runner QEMU, sin modificar el código.

## Registro pendiente de otra integrante

Completar con datos reales en el issue #11 o en la revisión de la PR J3:

- Persona que reproduce, fecha, sistema y revisión exacta.
- Versiones de herramientas y pareja OVMF utilizadas.
- Clon nuevo y ausencia de builds/caché Limine anteriores.
- Resultado de cada comando de la regresión y de `make image`.
- Ubicación o adjunto de logs reales; si falló, mensaje y causa sin sustituirlo por éxito.
- Confirmación de los doce recorridos, límites comprendidos y pasos adicionales necesarios.

Si falla una instrucción, corregir primero la guía y repetir el paso afectado. Una nota
sin ejecución o una captura de texto recreada no satisface la reproducción. La aceptación
requiere revisar ese registro, no solo marcar casillas.

## Límites del hito y continuación

Se ejecuta con una CPU, páginas de 4 KiB, q35/TCG, CPU qemu64 con NX, 256 MiB y Limine.
Las tareas J2 son de kernel; las pilas estáticas tienen canarios sin guarda. A4 tiene su
propio perfil aislado y pila de privilegios estática; no se mezcla con tareas preemptivas.
B4 observa copias acotadas, sin soporte SMP. FCFS/Lottery, comparaciones de rendimiento,
loader propio, heap general, servicios B6, shell, VFS/RAMFS, sincronización y deadlocks
siguen pendientes.

La próxima tarea independiente de código es B5 (#13). Debe separar ProcessId/ThreadId,
propiedad de recursos del proceso y pilas/contextos por thread, coordinar los consumidores
y definir la integración de usuario con arquitectura antes de usarla con el runtime J2.
