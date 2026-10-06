# Trabajo por issues para A, B y sus agentes

La fuente de tareas es el repositorio [so-minios](https://github.com/sandra-aliaga/so-minios/issues); el [Project mini-os-kanban](https://github.com/users/sandra-aliaga/projects/4) muestra su estado y persona. Son issues normales, no borradores privados exclusivos del tablero: se pueden leer y editar mediante `gh`.

| Persona | Cuenta | Etiqueta |
|---|---|---|
| A | sandra-aliaga | `persona:A` |
| B | KarlaBedregal | `persona:B` |
| A+B | Ambas | Ambas etiquetas y `integracion` |

Cada integrante usa su propia sesión de GitHub CLI y acceso al repo/Project. La autenticación de Sandra no se comparte con Karla ni con su agente. Si gh informa que faltan permisos de Project, revisar esa autorización desde su terminal; no hace falta reconstruir el tablero.

## 1. Obtener la siguiente tarea

Desde el clon, B puede listar sus tareas sin descargar todas las descripciones:

```sh
gh issue list --repo sandra-aliaga/so-minios --state open --label persona:B --json number,title,assignees,url
```

Para A, usar `persona:A`. Las listas también incluyen tareas compartidas. Leer solo el issue elegido y sus dependencias:

```sh
gh issue view 3 --repo sandra-aliaga/so-minios --json number,title,body,assignees,labels,url
```

El ejemplo corresponde a B1, el asignador físico. La tarjeta C0 contiene el acuerdo de interfaces y A1 el primer arranque. Las dependencias de B1 requieren C0 antes de integrar la API, pero las pruebas de lógica con mapas sintéticos pueden comenzar en paralelo.

El campo Persona y las etiquetas son estables; el campo Status del Project usa `Backlog`, `Ready`, `In progress`, `In review` y `Done`. Un issue abierto no implica que sus dependencias estén resueltas: consultar las referencias de su cuerpo y el estado de implementación.

## 2. Indicar que se comenzó

En GitHub CLI con la variante por nombre de campo:

```sh
gh project item-edit 4 --owner sandra-aliaga --url https://github.com/sandra-aliaga/so-minios/issues/3 --field Status --value "In progress"
```

Comprobar con `gh project item-edit --help` si la versión instalada acepta esa sintaxis. También admite IDs de item/campo/proyecto; obtenerlos con `gh project item-list` y `gh project field-list` si se usa una versión anterior.

Trabajar en la rama sugerida en el issue y respetar los archivos asignados. Antes de crear una rama, comprobar que el clon contiene la base vigente y que no hay cambios locales ajenos que puedan mezclarse.

## 3. Dejar un traspaso legible

Cuando termine una sesión, publicar un comentario breve con:

- Lo implementado y los archivos modificados.
- Comandos de validación y resultado real.
- Dependencia o fallo pendiente, si lo hay.
- Siguiente paso concreto y PR o commit relevante.

Escribir el texto en un archivo para conservar saltos de línea y caracteres literalmente:

```sh
gh issue comment 3 --repo sandra-aliaga/so-minios --body-file /tmp/minios-b1-avance.md
```

El archivo se prepara con resultados reales antes de ejecutar el comando. No copiar una plantilla de éxito si las comprobaciones no se ejecutaron.

## 4. Pedir revisión y completar

Cuando el código y su evidencia estén listos:

```sh
gh project item-edit 4 --owner sandra-aliaga --url https://github.com/sandra-aliaga/so-minios/issues/3 --field Status --value "In review"
```

El otro integrante revisa interfaces, criterios y pruebas. Después de integrar y cumplir la aceptación, mover a Done y cerrar el issue:

```sh
gh project item-edit 4 --owner sandra-aliaga --url https://github.com/sandra-aliaga/so-minios/issues/3 --field Status --value "Done"
gh issue close 3 --repo sandra-aliaga/so-minios
```

Una tarea dependiente no se declara lista por la mera existencia de otra tarjeta. Los cambios de estado reflejan trabajo comprobado; la implementación actual sigue registrada en CURRENT_STATE.md.

## 5. Encargo breve para un agente

> Trabaja como persona B en el issue #3 de sandra-aliaga/so-minios. Léelo con gh, comprueba dependencias y AGENTS.md y empieza las pruebas de lógica permitidas. Modifica solo su alcance, ejecuta los checks relevantes y deja un comentario de traspaso con evidencia. Coordina la API pública antes de integrar. Cambia a In progress al empezar y a In review cuando haya código revisable; no cierres antes de revisión e integración.

Cambiar persona y número para otros paquetes. `CLAUDE.md` apunta a estas reglas sin cargar todo el plan en cada sesión. Si el agente no tiene terminal, el integrante puede obtener el cuerpo con gh y proporcionárselo; la actualización automática requiere acceso efectivo a GitHub.

## 6. Fricción mínima

C0, A1 y B1 están inicialmente Ready; el resto comienza en Backlog por sus prerrequisitos. Hay prioridad P0 para el primer hito y P1 para las siguientes etapas; no se inventaron estimaciones de horas. Las tareas incluyen alcance, archivos, criterios y dependencias enlazadas. No hay un bot ni una sincronización automática adicional: gh y las reglas del issue bastan para empezar.

La guía de tareas se conecta con [el plan](OS_WORK_PLAN.md), [el equipo](TEAM.md), [los requisitos](COURSE_REQUIREMENTS.md) y [la instalación](SETUP.md). El Project es privado; sus colaboradores necesitan acceso para editar campos, además de leer los issues del repositorio.

Referencias de herramientas: [GitHub CLI Projects](https://cli.github.com/manual/gh_project) y [contexto de Claude Code](https://code.claude.com/docs/en/memory).
