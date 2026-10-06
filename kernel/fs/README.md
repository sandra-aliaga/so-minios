# Sistema de archivos virtual

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Preparar el sistema de archivos virtual de MiniOS.

## Responsabilidades

Operaciones comunes de VFS y primera implementación RAMFS en directorios separados.

## Fuera de su alcance

Sistemas de archivos complejos en disco, análisis de comandos y manejo directo de punteros de usuario.

## API pública

No existe una API todavía. Definir VFS antes de implementar RAMFS.

## Dependencias

Futuras interfaces públicas de memoria y sincronización. El despachador de llamadas adapta solicitudes de usuario a servicios de VFS.

## Estado bajo su responsabilidad

Futuro espacio de nombres, archivos abiertos, instancias de sistemas de archivos y contenido de RAMFS.

## Invariantes

Las operaciones VFS describen semántica común sin detalles internos de RAMFS. Los objetos siguen vivos mientras existan referencias; los identificadores tienen propiedad explícita.

## Modelo de concurrencia

Definir bloqueos de nombres y archivos, orden, vida útil de referencias, restricciones de IRQ, obligaciones del llamador y operaciones que pueden esperar.

## Métricas expuestas

Ninguna todavía. Las futuras instantáneas mostrarán cantidad de archivos e identificadores y uso de almacenamiento.

## Comportamiento ante errores

Rutas inexistentes, identificadores inválidos, operaciones no soportadas y fallos de memoria requieren errores recuperables.

## Cómo ampliar el módulo

Añadir un contrato VFS pequeño y documentado; después implementar RAMFS debajo con pruebas independientes.

## Trabajo futuro

Operaciones VFS, RAMFS, semántica de identificadores e integración con llamadas al sistema.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para ruta de shell a VFS/RAMFS (apartado 8). Son recorridos esperados, no funcionalidad implementada.
