# Instalación del entorno de desarrollo

Esta guía indica qué instala **cada integrante en su propia máquina**. La instalación de herramientas no genera por sí sola la imagen: `make image` prepara una carpeta EFI arrancable mediante Limine y `make test` ejecuta el hito completo; consultar [J3_RUNBOOK.md](boot/J3_RUNBOOK.md). El [estado actual](CURRENT_STATE.md) distingue lo implementado de lo pendiente.

El entorno de comprobación actual requiere x86-64. Para Windows, la ruta propuesta es WSL2 con Ubuntu, usando las herramientas Linux dentro de WSL. La ruta verificada de A1 es GCC nativo x86-64 en Linux, freestanding y sin librerías del host enlazadas. PR #28 registra reproducción en Ubuntu 26.04 sobre WSL2 con GCC 15/16 y siete recorridos QEMU; no hay flujo nativo MSVC.

## 1. Qué necesita cada integrante

| Herramienta | Para qué se usa | Quién la necesita |
|---|---|---|
| Git | Clonar, ramas, commits y revisión | Todos |
| Make y CMake | Comprobaciones y futura compilación | Todos |
| GCC/G++ con C++17 y headers de desarrollo | Compilar contratos y lógica sin hardware | Todos |
| Python 3.10 o posterior | Scripts de formato y análisis | Todos |
| clang-format y clang-tidy | Formato y análisis de C/C++ | Quienes modifican código |
| Ruff | Formato y análisis de los scripts Python | Quienes ejecutan el flujo completo de comprobación |
| prek | Hooks versionados antes de cada commit | Todos los que contribuyen código |
| QEMU 9.0 o posterior para x86-64 y OVMF | Ejecutar las imágenes con firmware UEFI | OS-A, equipo del bootloader y quienes reproduzcan demos |
| GDB | Depuración del futuro kernel | Recomendado para arquitectura y arranque |

No hace falta pagar un asistente para compilar, probar o contribuir. Un editor de texto es suficiente; VS Code es opcional. Tampoco hacen falta Docker, Node ni un plugin Mermaid para ver los diagramas en GitHub.

## 2. Windows: preparar WSL2

En **PowerShell como administrador**, consultar e instalar una distribución:

```powershell
wsl --list --online
wsl --install -d Ubuntu-26.04
```

El nombre debe aparecer en la lista; si se usa otra versión Ubuntu, registrar cuál. Reiniciar si Windows lo solicita, abrir Ubuntu y crear el usuario Linux. Comprobar desde PowerShell:

```powershell
wsl --list --verbose
```

La columna VERSION debe indicar 2 para la distribución elegida. Si una instalación existente usa WSL1, la documentación de Microsoft explica su conversión. Continuar los pasos siguientes **en la terminal Ubuntu**, no en PowerShell.

Mantener el clon en el sistema de archivos Linux de WSL, por ejemplo `~/proyectos/minios`, para trabajar con las herramientas Linux y permisos de scripts. Referencias oficiales: [instalar WSL](https://learn.microsoft.com/es-es/windows/wsl/install) y [entorno de desarrollo WSL](https://learn.microsoft.com/en-us/windows/wsl/setup/environment).

## 3. Ubuntu 24.04/26.04 o Ubuntu dentro de WSL

Instalar la base de desarrollo:

```sh
sudo apt update
sudo apt install git build-essential cmake python3 python3-venv pipx clang-format clang-tidy
```

`build-essential` aporta compilador, Make y headers de desarrollo. Ruff y prek se instalan como herramientas aisladas mediante pipx:

```sh
pipx install ruff
pipx install prek
pipx ensurepath
```

Cerrar y abrir la terminal después de ensurepath para aplicar PATH. Si una herramienta ya existe y funciona, no es necesario instalarla por una segunda vía. Referencias: [build-essential de Ubuntu](https://packages.ubuntu.com/noble/build-essential), [pipx de Ubuntu](https://packages.ubuntu.com/noble/pipx), [instalación de Ruff](https://docs.astral.sh/ruff/installation/) e [instalación de prek](https://prek.j178.dev/installation/).

Ubuntu 24.04 sirve para formato, contratos y compilación, pero su QEMU 8.2 no es
compatible con la ruta PIC/PIT actual. Para arranque se requiere QEMU 9.0 o posterior;
CI usa Ubuntu 26.04. El motivo y la reproducción están en [CI.md](CI.md).

En Ubuntu 26.04, para el equipo que hará pruebas de arranque y depuración:

```sh
sudo apt install qemu-system-x86 ovmf gdb
```

Comprobar el ejecutable y localizar los archivos de firmware instalados:

```sh
qemu-system-x86_64 --version
dpkg -L ovmf
```

No copiar rutas de firmware de otra máquina sin comprobarlas. Comprobar una pareja compatible de archivos OVMF CODE/VARS para el script. Los [paquetes QEMU](https://packages.ubuntu.com/resolute/qemu-system-x86) y [OVMF](https://packages.ubuntu.com/resolute/ovmf) están en el catálogo oficial de Ubuntu.

## 4. Arch Linux

Actualizar e instalar herramientas desde los repositorios de la distribución:

```sh
sudo pacman -Syu --needed git base-devel cmake python python-pipx clang
```

El paquete clang contiene clang-format y clang-tidy. Instalar las herramientas Python y abrir una nueva terminal:

```sh
pipx install ruff
pipx install prek
pipx ensurepath
```

Para arranque y depuración:

```sh
sudo pacman -S --needed qemu-system-x86 edk2-ovmf gdb
qemu-system-x86_64 --version
pacman -Ql edk2-ovmf
```

Referencias de paquetes: [clang](https://archlinux.org/packages/extra/x86_64/clang/), [python-pipx](https://archlinux.org/packages/extra/any/python-pipx/), [QEMU x86](https://archlinux.org/packages/extra/x86_64/qemu-system-x86/) y [edk2-ovmf](https://archlinux.org/packages/extra/any/edk2-ovmf/).

## 5. Clonar y activar el flujo del proyecto

Clonar el repositorio del equipo (requiere acceso si es privado):

```sh
git clone https://github.com/sandra-aliaga/so-minios.git minios
cd minios
```

Si el clon ya existe, entrar en su carpeta. No ejecutar git init dentro de un clon existente. Configurar nombre y correo reales si Git aún no los conoce:

```sh
git config user.name "Tu nombre"
git config user.email "tu-correo@example.com"
```

Comprobar que las herramientas estén disponibles:

```sh
git --version
make --version
cmake --version
g++ --version
python3 --version
clang-format --version
clang-tidy --version
ruff --version
prek --version
```

En la raíz del repositorio, instalar el hook en **cada clon** y comprobar la base:

```sh
make hooks
make format-check
make check
make lint
prek run --all-files
```

`make format-check` no modifica fuentes. `make format` se usa después de editar y sí las modifica. `make check` compila headers y ejecuta tests host; `make kernel` genera el ELF y `make test` añade QEMU. Los hooks no sustituyen pruebas de comportamiento que se añadan más adelante.

## 6. Versiones y reproducibilidad

La base se verificó en el entorno Linux actual con GCC 16.2.1, CMake 4.4.2, clang-format 22.1.8, Python 3.14.7, Ruff 0.16.4 y prek 0.5.3. Es un registro de prueba, no una afirmación de que esas versiones estén disponibles en todos los sistemas ni una obligación de actualizar toda la máquina a ellas.

La configuración requiere CMake 3.16 o posterior y C++17. CI fija clang-format 22.1.8 y Ruff 0.16.4; usar esas versiones para reproducir su formato. Consultar [CI.md](CI.md). Si la distribución usa un nombre versionado, Make permite indicarlo, por ejemplo:

```sh
make CLANG_FORMAT=clang-format-22 format-check
```

Ese ejemplo solo corresponde a quien tenga instalado ese ejecutable en la versión acordada. También puede instalarse de forma aislada con `pipx install clang-format==22.1.8`. El [runbook J3](boot/J3_RUNBOOK.md) registra las versiones de su reproducción y una alternativa aislada para ejecutar las versiones exactas de formato. No se instalaron Ubuntu/WSL durante J3. La regresión QEMU actual en Arch y la reproducción histórica en WSL2 se documentan por separado en el runbook.

## 7. Qué falta instalar o fijar para el arranque

A1 fija GCC, Limine y la ejecución con OVMF en [A1_RUNBOOK.md](boot/A1_RUNBOOK.md). Para el loader propio quedan las siguientes decisiones:

- Método de compilación de la aplicación UEFI propia y producción de PE/COFF. Registrar el toolchain elegido; no adivinar que un ELF del kernel sea una aplicación UEFI.
- Herramientas de empaquetado FAT/ISO según la ruta implementada. Añadirlas cuando el script real las use, con un comando de instalación probado.
- Reproducción en las máquinas del equipo; la conexión interactiva GDB sigue sin verificarse.

No instalar un compilador cruzado, NASM o un SDK UEFI arbitrarios solo por aparecer en otra guía. Primero acordar el método del proyecto y documentarlo aquí. A1 fija GCC/ELF y Limine 12.9.3; el método de compilación del loader propio y el empaquetado final siguen pendientes. Consultar [A1_RUNBOOK.md](boot/A1_RUNBOOK.md).

## 8. Problemas frecuentes

| Situación | Acción |
|---|---|
| ruff o prek no se encuentran | Ejecutar pipx ensurepath, abrir una nueva terminal y comprobar versiones |
| Falla el formato en una máquina y en otra no | Comparar versiones de clang-format y usar la acordada por el equipo |
| `make check` rechaza la arquitectura | Las comprobaciones actuales requieren host x86-64; registrar el caso antes de cambiar CMake |
| Git rechaza instalar el hook | Verificar que sea un clon real y que su `.git` sea escribible |
| `--all-files` omite comprobaciones | Solo toma archivos registrados en Git; para archivos nuevos sin registrar usar `prek run --files <rutas>` |
| No arranca `make run` | Verificar QEMU/OVMF y consultar el log y el runbook A1; hoy debe alcanzar MINIOS_BOOT_OK |

## 9. Continuar desde el hito integrado

Después de preparar herramientas, leer [el reparto](TEAM.md), [el estado actual](CURRENT_STATE.md)
y [el runbook J3](boot/J3_RUNBOOK.md). A1/A2, B1/J1, B2/B3, C0/A3, J2, A4 y B4 están
integrados. J3 requiere reproducción por otra integrante; B5 prepara procesos/threads de
usuario y B6 los servicios necesarios para la shell A5. El equipo del loader puede validar
el mismo ELF por su ruta propia. Registrar pasos adicionales y resultados reales.
