"""Conversación reproducible con la shell CPL 3 por el puerto serie de QEMU."""

import re
import time

PROMPT = "minios> "
STEPS = (
    (b"help\r\n", r"Comandos: help .*exit"),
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
    if step == len(STEPS):
        if "MINIOS_SHELL_OK" in text[cursor:]:
            verify(step - 1, text[cursor:])
            if PROMPT in text[cursor:]:
                raise RuntimeError("La shell volvió a pedir comandos después de exit")
            return step + 1, len(text)
        return step, cursor
    prompt = text.find(PROMPT, cursor)
    if prompt < 0:
        return step, cursor
    if step == 0:
        if "MiniOS shell (CPL 3)" not in text[:prompt]:
            raise RuntimeError("Falta el saludo de la shell de usuario")
    else:
        verify(step - 1, text[cursor:prompt])
    send(process, STEPS[step][0])
    return step + 1, prompt + len(PROMPT)
