# Páginas físicas

Bitmap de dos bits por página: reservada, libre, asignada y pendiente de recuperación. La API pública `physical.hpp` devuelve errores explícitos, no asigna heap y no accede a hardware. Cada instancia toma prestado un bitmap que debe seguir vivo y reservado.

Solo se asignan páginas completas Usable al inicio; página cero, bordes parciales, firmware, imagen y tipos desconocidos permanecen reservados. `reclaim_bootloader()` exige haber abandonado todas las referencias al loader; no es una liberación genérica de memoria reservada.

El llamador serializa todas las operaciones y métricas. El kernel actual usa una CPU e IF=0. La integración conserva el bitmap en Kernel y administra RAM bajo 4 GiB; las pruebas host pueden aportar otro tamaño.

Ver [ADR-007](../../../docs/decisions/ADR-007-physical-pages-and-owned-paging.md) y [J1_RUNBOOK.md](../../../docs/boot/J1_RUNBOOK.md).
