# Entregables de MiniOS (LaTeX)

Este directorio reúne la **plantilla estética común** y los documentos entregables del proyecto **MiniOS** (informe técnico, manual de usuario, pruebas y experimentos, entre otros). El objetivo es que cada integrante trabaje de forma independiente en su carpeta manteniendo exactamente la misma identidad visual institucional de la **UNSA**.

## Estructura recomendada

```text
entregables/
├── Makefile                  # Compilación reproducible (pdflatex + bibtex)
├── README.md                 # Esta guía
├── plantilla/
│   ├── minios-unsa.sty       # Estilo compartido (portada, colores, secciones, tablas, código, IEEE)
│   ├── referencias.bib       # Bibliografía común en formato IEEE
│   └── assets/
│       └── logo-unsa.jpg     # Escudo oficial de la UNSA
├── ejemplo/
│   ├── main.tex              # Documento de muestra (plantilla lista para copiar)
│   └── main.pdf              # Vista previa compilada
├── informe-tecnico/          # (Por crear) Copiar desde ejemplo/
├── manual-usuario/           # (Por crear) Copiar desde ejemplo/
└── pruebas-experimentos/     # (Por crear) Copiar desde ejemplo/
```

## Cómo empezar un nuevo entregable

1. Copia la carpeta `ejemplo/` con el nombre de tu entregable:

   ```sh
   cd entregables
   cp -r ejemplo manual-usuario
   ```

2. Abre `manual-usuario/main.tex` y ajusta los metadatos del preámbulo:
   - `\miniostipo{Manual de Usuario}`
   - `\miniostitulo{...}` y `\miniossubtitulo{...}`
   - `\minioscodigo{MINIOS-MAN-01}`, `\miniosversion{v1.0}`, `\miniosfecha{...}`
   - Opcionalmente `\miniosdocente{...}`, `\miniosfacultad{...}`, `\miniosescuela{...}` y `\miniosintegrantes{...}`
3. Reemplaza las secciones de muestra por tu contenido.
4. Compila el PDF desde `entregables/`:

   ```sh
   make doc DIR=manual-usuario
   ```

Para volver a compilar el documento de muestra basta con ejecutar `make ejemplo`, y para limpiar los archivos auxiliares (`*.aux`, `*.log`, `*.toc`, etc.) ejecuta `make clean`.

## Reglas estéticas integradas en `minios-unsa.sty`

- **Color institucional único:** toda la decoración utiliza únicamente el **granate institucional de la UNSA** (`#7B0E22`) y sus tintes suaves junto a neutros (carbón, grises y blanco). No añadas colores extra en tablas, cajas ni código.
- **Tipografía:** Palatino (`mathpazo`) para lectura cómoda en el cuerpo, Helvetica (`helvet`) para encabezados, portada y tablas, y fuente monoespaciada para código y consola.
- **Citas IEEE:** usa `\cite{clave}` sobre `../plantilla/referencias.bib` (o tu propio `.bib`) y cierra el documento con `\hacerbibliografia{../plantilla/referencias}`. El estilo `ieeetr` + `cite` numera y agrupa automáticamente las citas al estilo IEEE (`[1]`, `[1]–[3]`).
- **No edites `minios-unsa.sty` sin coordinar:** cualquier cambio en el `.sty` impacta a todos los entregables.

## Bloques y comandos disponibles

| Recurso | Uso principal |
| --- | --- |
| `\hacerportada` / `\hacerindice` | Portada formal con escudo UNSA, metadatos y cuadro de integrantes; índice general estilizado. |
| `\miniosparte{Etiqueta}{Título}{Resumen}` | Divisor visual para separar bloques grandes del documento. |
| `cajanota`, `cajaresumen`, `cajaalerta`, `cajapasos` | Cajas de destacado para notas técnicas, hallazgos, advertencias y procedimientos paso a paso. |
| `tablaformal`, `fichatecnica`, `tablaequipo` | Tablas con cabecera granate, fichas parámetro-valor y distribución de integrantes/roles. |
| `codigominios[Lenguaje]{Título}` | Bloques de código fuente con numeración, soporte UTF-8 y resaltado monocromático/granate. |
| `consolaminios{Título}` | Salidas reales de QEMU, COM1 o consola interactiva `minios>`. |
| `\comando{...}`, `\archivo{...}`, `\etiqueta{...}` | Resaltado en línea para comandos, rutas y marcas de estado en negrita granate. |
| `\figuraminios` / `\espaciocaptura` | Inserción de figuras enmarcadas o marcadores elegantes para capturas pendientes. |
