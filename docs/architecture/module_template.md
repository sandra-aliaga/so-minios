# Plantilla de documentación de módulo

Copiar las secciones relevantes al README del módulo y mantenerlo breve para poder leerlo antes de editar. Todos los documentos Markdown, actuales y futuros, deben estar en español. Mantener rutas, identificadores y nombres de APIs tal como aparecen en el código; los identificadores y APIs permanecen en inglés; los comentarios y docstrings se escriben en español.

## Responsabilidad

¿Qué estado y comportamiento pertenecen a este módulo? ¿Qué corresponde a otros módulos?

## Estado actual

Distinguir comportamiento implementado, declaraciones, elementos pendientes y planes futuros.

## Interfaz pública

Enumerar headers, consumidores permitidos, propiedad y vida útil, resultados de error, valores opcionales y llamadas que puedan esperar. Mantener privadas las estructuras internas.

## Dependencias

Enumerar dependencias públicas necesarias y relaciones expresamente prohibidas.

## Invariantes y concurrencia

Documentar invariantes, datos concurrentes, bloqueos que los protegen, orden de bloqueos, reglas de interrupciones y obligaciones del llamador. Si algo está pendiente, indicar la decisión necesaria sin inventar garantías.

## Observación y control

Documentar coherencia y unidades de las instantáneas de solo lectura por separado de las operaciones de control soportadas.

## Validación

Indicar comprobaciones relevantes o pasos de demostraciones reproducibles, junto con sus limitaciones.

## Próximo trabajo y decisiones abiertas

Identificar la siguiente responsabilidad y las decisiones necesarias antes de implementarla.
