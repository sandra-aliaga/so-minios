# Responsabilidades del equipo

Dos integrantes desarrollan el OS y otros dos el bootloader. Los nombres reales siguen pendientes de asignar; este reparto usa **OS-A**, **OS-B**, **Boot-A** y **Boot-B** como roles. Son los responsables propuestos por el [plan paralelo](OS_WORK_PLAN.md), no personas adicionales. Ser responsable significa entender el área, realizar la primera revisión y mantener su documentación, no tener exclusividad de edición.

| Área | Responsable principal | Revisor | Momento de trabajo |
|---|---|---|---|
| Loader UEFI: lectura y carga ELF | Boot-A | Boot-B y OS-A | Desde octubre, en paralelo al OS |
| Loader UEFI: mapa, tablas y transferencia | Boot-B | Boot-A y OS-A | Desde octubre; integrar cada hito funcional |
| BootInfo compartido | Ambos equipos; OS-A coordina consumidores | OS-B y equipo del bootloader | Mantener v1; coordinar todo cambio |
| Adaptador Limine / compilación / entrada del kernel | OS-A | OS-B y Boot-B | Primera prioridad del OS |
| Arquitectura / excepciones / timer / contextos | OS-A | OS-B | Base de memoria y ejecución |
| Memoria física y virtual genérica | OS-B | OS-A | En paralelo con pruebas de lógica; integración temprana |
| Procesos / PCB / threads / scheduler | OS-B | OS-A | Después de acordar contextos y recursos |
| Entrada de llamadas específica de arquitectura | OS-A | OS-B | Antes de la shell de usuario |
| Despacho y ciclo de vida de usuario | OS-B | OS-A | Integrar con entrada de llamadas y procesos |
| Consola / shell de usuario | OS-A | OS-B | Cuando haya ejecución y ABI de usuario |
| VFS / RAMFS | OS-A | OS-B | Después de estabilizar la plataforma básica |
| Sincronización / deadlocks | OS-B | OS-A | Requisitos obligatorios; después de threads y esperas |
| Monitor / cargas de experimentos | OS-B | OS-A | Añadir solo sobre APIs y datos reales |
| Pruebas de cada área | Responsable del área | El otro integrante | En cada paquete |
| Manual / informe / defensa | Todos; cada uno explica su área | Revisión cruzada | Mantener desde los primeros hitos |

Durante la primera semana, OS-A concentra plataforma y OS-B memoria y ejecución. Más adelante OS-A toma shell y VFS mientras OS-B continúa con sincronización y deadlocks; avisar antes de cambiar responsables de archivos. IPC adicional y políticas opcionales no desplazan los nueve requisitos de la [consigna](COURSE_REQUIREMENTS.md).

Antes de editar en paralelo, acordar archivos, interfaces y pruebas de integración. La compilación y la inicialización central las coordina OS-A; los módulos de OS-B entregan interfaces públicas para conectarse. No esperar al último día para juntar ramas.
