"""Conversación reproducible con la shell CPL 3 por el puerto serie de QEMU."""

import re
import time

PROMPT = "minios> "
_ANSI_ESCAPE = re.compile(r"\x1b\[[0-9;]*m")
STEPS = (
    (
        b"help\r\n",
        r"(?m)^COMANDOS\n  help +\S.*\n  echo \[texto\] +\S.*\n"
        r"  id +\S.*\n  info +\S.*\n  mem +\S.*\n  sched +\S.*\n  exit \[codigo\] +\S.*\n"
        r"\nARCHIVOS\n  ls +\S.*\n  touch /nombre +\S.*\n  cat /nombre +\S.*\n"
        r"  write /nombre \[texto\] +\S.*$",
    ),
    (b"echo hola mundo\n", r"(?m)^hola mundo$"),
    (b"id\n", r"(?m)^pid=(\d+) tid=(\d+)$"),
    (b"info\n", r"abi=1 procesos=(\d+) threads=(\d+) llamadas=(\d+) reintentos/errores=(\d+)"),
    (b"mem\n", r"paginas total=(\d+) libres=(\d+) asignadas=(\d+)"),
    (b"sched\n", r"threads runnable=(\d+) running=(\d+) blocked=(\d+) ticks=(\d+) hz=(\d+)"),
    (b"desconocido\n", r"Error: comando desconocido"),
    (b"help extra\n", r"Error: argumentos invalidos"),
    (b"echo a b c d e\n", r"Error: demasiados argumentos"),
    (b"exit -1\n", r"Error: argumentos invalidos"),
    (b"x" * 70 + b"\n", r"Error: linea demasiado larga"),
    (b"echo holx\x7fa\n", r"(?m)^hola$"),
    (b"echo tab\tok\n", r"(?m)^tab ok$"),
    (b"  \t\n", r"^\s*$"),
    (b"ls\n", r"(?m)^No hay archivos creados\.$"),
    (b"touch /demo\n", r"(?m)^OK$"),
    (b"write /demo hola ramfs\n", r"(?m)^OK$"),
    (b"cat /demo\n", r"(?m)^hola ramfs$"),
    (b"ls\n", r"(?m)^demo bytes=10$"),
    (b"touch /demo\n", r"Error archivo: ya existe"),
    (b"cat /missing\n", r"Error archivo: no existe"),
    (b"touch ../bad\n", r"Error archivo: ruta invalida"),
    (b"touch /nested/file\n", r"Error archivo: ruta invalida"),
    (b"write /demo x\n", r"(?m)^OK$"),
    (b"cat /demo\n", r"(?m)^x$"),
    (b"write /demo\n", r"(?m)^OK$"),
    (b"ls\n", r"(?m)^demo bytes=0$"),
    (b"cat /demo\n", r"(?m)^cat /demo\n\s*$"),
    (b"touch /n1\n", r"(?m)^OK$"),
    (b"touch /n2\n", r"(?m)^OK$"),
    (b"touch /n3\n", r"(?m)^OK$"),
    (b"touch /n4\n", r"(?m)^OK$"),
    (b"touch /n5\n", r"(?m)^OK$"),
    (b"touch /n6\n", r"(?m)^OK$"),
    (b"touch /n7\n", r"(?m)^OK$"),
    (b"touch /full\n", r"Error archivo: volumen lleno"),
    (b"cat /demo\n", r"(?m)^cat /demo\n\s*$"),
    (b"exit 7\n", r"(?m)^Salida: 7$"),
)


def send(process, command):
    # Entrada real al UART; el ritmo evita saturar su FIFO al probar líneas largas.
    for character in command:
        process.stdin.write(bytes([character]))
        process.stdin.flush()
        time.sleep(0.002)


def verify(index, text):
    command, pattern = STEPS[index]
    match = re.search(pattern, text)
    if match is None:
        raise RuntimeError(f"Respuesta incorrecta a {command!r}: {text!r}")
    numbers = tuple(map(int, match.groups()))
    valid = True
    if index == 2:
        valid = all(value > 0 for value in numbers)
    elif index == 3:
        valid = all(value > 0 for value in numbers[:3])
    elif index == 4:
        total, free, allocated = numbers
        valid = total > 0 and total == free + allocated
    elif index == 5:
        runnable, running, blocked, _, frequency = numbers
        valid = runnable == 0 and running == 1 and blocked == 0 and frequency == 100
    if not valid:
        raise RuntimeError(f"Métricas incoherentes a {command!r}: {text!r}")


def advance(process, text, step, cursor):
    """Devuelve etapa/cursor; len(STEPS)+1 significa conversación terminada."""
    if step > len(STEPS):
        return step, cursor
    clean = _ANSI_ESCAPE.sub("", text)
    if step == len(STEPS):
        if "MINIOS_SHELL_OK" in clean[cursor:]:
            verify(step - 1, clean[cursor:])
            if PROMPT in clean[cursor:]:
                raise RuntimeError("La shell volvió a pedir comandos después de exit")
            return step + 1, len(clean)
        return step, cursor
    prompt = clean.find(PROMPT, cursor)
    if prompt < 0:
        return step, cursor
    if step == 0:
        if "MiniOS shell (CPL 3)" not in clean[:prompt]:
            raise RuntimeError("Falta el saludo de la shell de usuario")
    else:
        verify(step - 1, clean[cursor:prompt])
    send(process, STEPS[step][0])
    return step + 1, prompt + len(PROMPT)
