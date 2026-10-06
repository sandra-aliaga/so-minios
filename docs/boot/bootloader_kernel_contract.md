# Transferencia del bootloader al kernel

Contrato v1 aceptado para el arranque académico de MiniOS. Ambas rutas entregan el mismo BootInfo y estado de máquina al kernel genérico. Leer `boot_protocol.md`, el header compartido y ADR-004. A1 implementa la ruta Limine y entrada común; la ruta UEFI propia sigue pendiente. Ver [A1_RUNBOOK.md](A1_RUNBOOK.md).

## Decisiones acordadas

| Aspecto | Decisión |
|---|---|
| Plataforma inicial | x86-64, QEMU con máquina q35, firmware UEFI OVMF y una CPU |
| Ruta propia | Aplicación UEFI que carga el kernel y prepara la transferencia |
| Ruta de desarrollo | Limine en UEFI, con versión y revisión de protocolo fijadas antes de integrar |
| Kernel | ELF64 little-endian ET_EXEC estático para EM_X86_64, sin PIE ni reubicaciones |
| Base virtual | `0xffffffff80000000`, definida por kKernelVirtualBase |
| Ubicación física | Bloque contiguo elegido por el loader, registrado en BootInfo |
| Acceso a memoria física | HHDM, con offset entregado en BootInfo; sin asumir identidad |
| Paginación | Cuatro niveles; unidad de páginas y asignación de 4 KiB |
| Entrada común | Símbolo Assembly `_start`, indicado por e_entry del ELF |
| Entrada a C++ | `kernel_entry(const minios::boot::BootInfo* info)`, enlace C, no retorna |
| Diagnóstico inicial | Puerto serie COM1 en QEMU, inicializado por cada componente que lo use |
| Memoria del OS | Asignador físico y tablas de páginas propios del kernel |

Las tablas nuevas del loader propio y del kernel usan páginas de 4 KiB como base inicial. El kernel puede recibir tablas heredadas de Limine con páginas mayores: no las modifica suponiendo hojas de 4 KiB, sino que las reemplaza por sus propias tablas. Los experimentos de páginas grandes quedan para después.

## Carga del ELF

El equipo del kernel produce un ELF con program headers PT_LOAD. El loader valida clase, endianness, máquina, tipo, tamaños de headers, offsets dentro del archivo, sumas sin desbordamiento, `p_filesz <= p_memsz`, alineación y segmentos sin solapamiento de páginas. `p_align` es 4096 en esta primera versión y `p_offset` es congruente con `p_vaddr` módulo 4096. El segmento inicial comienza en kKernelVirtualBase y todos caben en los 2 GiB superiores sin desbordamiento de uint64.

El loader reserva un único bloque físico alineado a 4096 para todo el intervalo virtual de la imagen. La dirección destino de un segmento es `kernel_physical_base + (p_vaddr - kKernelVirtualBase)`. Esta fórmula define la carga: `p_paddr` no fija una reserva física y no sustituye al campo de BootInfo. Poner a cero el bloque, copiar p_filesz bytes de cada segmento y conservar a cero los bytes restantes hasta p_memsz, incluida `.bss`. Reservar también los huecos de la imagen como Kernel.

Mapear cada segmento en p_vaddr: lectura presente, escritura solo con PF_W y ejecución solo con PF_X. No aceptar segmentos W+X, intérprete PT_INTERP ni carga dinámica PT_DYNAMIC. No aplicar reubicaciones; el enlazador produce una imagen resuelta. e_entry corresponde a `_start` y está dentro de un segmento ejecutable. Los huecos pueden permanecer sin mapeo en la vista de enlace, aunque se reserven físicamente.

linker.ld materializa estas reglas, exportar `__kernel_image_start` y `__kernel_image_end` (inicio y final exclusivo redondeados a página de la reserva virtual) y declarar `_start` como entrada. make kernel genera y comprueba el ELF; la ruta verificada usa GCC nativo x86-64 freestanding. Las restricciones del kernel incluyen compilación freestanding, sin excepciones, RTTI, PIE, red zone, constructores globales ni instrucciones SIMD antes de inicializarlas. El perfil de herramientas y límites está documentado en A1_RUNBOOK.md; las comprobaciones host de headers siguen siendo distintas del arranque real.

Referencia de formato: [program headers ELF](https://refspecs.linuxfoundation.org/elf/gabi4%2B/ch5.pheader.html). La base, la reserva contigua y las restricciones anteriores son decisiones propias de MiniOS.

## Estado de máquina y llamada

1. Ejecutar en el procesador de arranque, en modo largo x86-64 y anillo 0. No iniciar CPU secundarias. El soporte SMP se pospone.
2. Mantener cuatro niveles de paginación, CR0.PE/PG/WP activos, CR4.PAE activo y CR4.LA57 desactivado. EFER.LME/LMA/NXE están activos; el perfil QEMU debe ofrecer NX. El loader/adaptador rechaza una CPU incompatible antes de entrar. Los segmentos y HHDM están mapeados como describe el protocolo.
3. Proporcionar una pila exclusiva escribible de al menos 16 KiB, accesible mediante HHDM y marcada BootloaderReclaimable. RSP apunta a su extremo superior, alineado a 16 bytes. El loader o adaptador **salta** a `_start`; no crea una dirección de retorno. El kernel nunca vuelve al loader.
4. RDI contiene el puntero virtual HHDM, alineado a 8, a BootInfo. Los demás registros generales no tienen garantías. `_start` conserva el argumento y llama a `kernel_entry` con ABI System V AMD64; antes de CALL RSP módulo 16 vale 0 y al entrar a C++ vale 8. Esta transición pertenece a `kernel/arch/x86_64/src/boot/`.
5. IF=0 y DF=0. Proporcionar GDT y segmentos válidos de anillo 0, conservando su memoria hasta reemplazarlos. La IDT heredada no es un servicio del contrato; `_start` instala manejo temprano de excepciones antes de operaciones que puedan fallar. IF=0 no bloquea NMI: la transición debe documentar su tratamiento y no asumir manejadores del firmware reutilizables.
6. No depender de FPU/SIMD, TLS ni un runtime C++ alojado. El kernel configura GDT/IDT, memoria, hardware y temporizador antes de habilitar interrupciones. No asumir estado del PIC/APIC por proceder de un loader concreto.
7. La transferencia ocurre después de ExitBootServices en ambas rutas UEFI. No hay llamadas a boot services ni protocolos de dispositivos UEFI desde el kernel. Los servicios runtime UEFI quedan fuera del alcance inicial.

UEFI x64 usa su propia convención, distinta de System V. El loader propio debe usar una rutina Assembly o un puente de ABI explícito para establecer RDI, RSP y el salto. No basta con invocar un puntero C++ usando la convención predeterminada de la aplicación UEFI. Referencia: [convenciones UEFI x64](https://uefi.org/specs/UEFI/2.10/02_Overview.html#x64-platforms).

## Ruta UEFI propia

`boot/custom/` implementa lectura del archivo mediante servicios UEFI, validación y carga ELF, reservas, construcción de tablas de páginas y BootInfo, mapa final y salida de boot services. Preparar previamente capacidad para mapa normalizado y reservas de transferencia. Obtener el mapa final con GetMemoryMap y su MapKey; no invalidarlo con nuevas asignaciones antes de ExitBootServices.

Si la clave cambia y ExitBootServices falla, volver a obtener el mapa y reintentar siguiendo las restricciones UEFI. Reconstruir el mapa MiniOS sin perder reservas de pila, imagen, tablas, búferes y descriptores. No cambiar las tablas requeridas por el firmware antes de terminar las llamadas que las necesitan; activar el entorno acordado al terminar boot services. Las tablas iniciales propias deben mantener accesible la rutina de transición hasta el salto, además de imagen, pila y HHDM.

Referencia: [GetMemoryMap y ExitBootServices](https://uefi.org/specs/UEFI/2.10/07_Services_Boot_Services.html?highlight=exitbootservice).

## Ruta Limine y adaptador

Limine carga la misma imagen ELF. La solicitud nativa Entry Point debe dirigir la entrada a `limine_entry`, el adaptador de arquitectura, en vez de `_start`. El ELF conserva e_entry=`_start` para el loader propio. Fijar una versión que soporte esta solicitud y comprobarla durante la integración: Limine no entrega BootInfo MiniOS directamente.

El adaptador obtiene HHDM, mapa de memoria y Executable Address mediante respuestas nativas, comprueba la base virtual fija y construye BootInfo en almacenamiento reservado. Obtiene kernel_byte_size de los límites ELF/enlace validados, nunca de la primera región del mapa marcada como ejecutable. Normaliza regiones, separa la imagen de otros datos y convierte punteros nativos HHDM a las direcciones físicas exigidas por los campos. Requiere revisión de protocolo con las garantías HHDM necesarias; solicitar cuatro niveles y no solicitar inicio multiprocesador ni módulos en esta fase.

No dar por hecho que Reserved está mapeado ni que hay identidad. Si una tabla ACPI opcional no cumple cobertura, no publicarla o establecer primero su mapeo. Proporcionar una pila reservada suficiente, normalizar flags y estado de entrada y saltar a `_start` con BootInfo en RDI. Los headers nativos no salen de arquitectura. Cualquier respuesta obligatoria ausente impide la entrada genérica.

Referencia: [protocolo Limine](https://github.com/Limine-Bootloader/limine-protocol/blob/trunk/PROTOCOL.md). La revisión de protocolo y la versión de distribución son elecciones distintas; registrar ambas y sus garantías al incorporar la dependencia.

## Propiedad y recuperación

El mapa final excluye de Usable toda memoria viva. Marcar la imagen contigua Kernel y los datos temporales del loader BootloaderReclaimable; preservar ACPI y firmware según sus tipos. El kernel implementa su asignador usando solo páginas completas Usable, copia los datos necesarios, crea sus tablas y una pila propia y confirma el reemplazo de descriptores.

Recuperar BootloaderReclaimable solo tras dejar de usar **todos** los datos, pila, código de transición, tablas y descriptores ubicados allí. El cambio de CR3 por sí solo no basta. Si se conserva un búfer temporal, conservar también su reserva. El nuevo HHDM puede mantener el offset para facilitar la transición; el kernel decide sus permisos y evita alias escribibles de código y acceso de usuario a memoria del kernel.

## Evidencia académica y aceptación

- Cargar segmentos y comprobar que `.bss` empieza en cero.
- Registrar por serie entrada, versión, tamaño, offset HHDM y reservas de imagen; no usar servicios UEFI para imprimir después de salir.
- Validar campos obligatorios y producir diagnóstico controlado ante un contrato inválido.
- Demostrar que el asignador no devuelve páginas de imagen, pila ni tablas activas.
- Provocar un fallo de página controlado tras instalar el manejo de excepciones y explicar dirección, causa y permisos.
- Reemplazar tablas y pila del arranque; demostrar recuperación de regiones temporales solo al dejar de usarlas.
- Arrancar el mismo ELF por las dos rutas y comparar contrato normalizado, sin exigir idénticas direcciones físicas ni offset HHDM.

A1_RUNBOOK.md registra las pruebas realizadas: make smoke ejecuta entrada, rechazo de cabecera/reserva y excepción fatal. Reservas del asignador, tablas propias y paridad con el loader UEFI propio siguen pendientes para los hitos posteriores. BIOS, SMP, reubicaciones, servicios runtime y filesystem de disco quedan para después. El contrato no expone procesos, colas del planificador ni estructuras de filesystem.
