# Espacio de usuario

Fase 0: solo existen directorios para la shell y las demostraciones. No hay entorno de ejecución de usuario, ABI de llamadas al sistema ni cargador de ejecutables.

La futura shell pertenece a `shell`. Los programas educativos controlados pertenecen a `programs/demos`: trabajo de CPU, E/S, contención, presión de memoria, trazas e interbloqueos intencionales.

Los programas deben usar una ABI compartida de llamadas al sistema, documentada explícitamente. Nunca deben incluir headers privados del kernel ni leer sus colas o tablas de procesos. El monitor proporciona observaciones y controles soportados; la shell analiza comandos y presenta resultados.

Antes de implementar, acordar formato de ejecutables, soporte de inicio y ejecución, layout del espacio de usuario, ABI y comunicación de errores. Documentar entradas, resultados esperados, condiciones de terminación y límites de reproducibilidad de cada demo. No asumir garantías de bloqueo del kernel para APIs de usuario que todavía no existen.
