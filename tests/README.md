# Pruebas

Fase 0: existen comprobaciones de contratos en tiempo de compilación en `contracts/boot_contract.cpp`. No hay pruebas de comportamiento durante la ejecución ni pruebas de arranque.

Las pruebas específicas pertenecen a `scheduler`, `memory`, `sync` y `syscall`. Las comprobaciones entre módulos y de arranque con QEMU pertenecen a `integration`. Cuando sea práctico, la lógica pura de políticas debe poder probarse sin hardware; no inventar abstracciones solo para introducir mocks.

`make check` compila cada header público por separado y verifica tamaños, alineación y offsets de los campos del arranque. Estas comprobaciones no demuestran un kernel funcional ni recopilación de métricas durante la ejecución.

Al añadir comportamiento, probar mediante la interfaz pública del módulo, cubrir invariantes y errores relevantes y documentar el comando y el entorno de prueba. La evidencia de integración debe proceder de una imagen y una ruta de arranque reales.
