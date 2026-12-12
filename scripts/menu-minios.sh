#!/usr/bin/env bash
set -u

repo_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd) || exit 1
cd "$repo_dir" || exit 1
build_dir=${BUILD_DIR:-build}

modes=(
    'normal|Arranque básico|Busca MINIOS_BOOT_OK y MINIOS_TIMER_OK. La prueba del temporizador termina sola.|MINIOS_TIMER_OK'
    'shell|Consola interactiva|En minios>, prueba help, id, mem, sched y ls. Crea un archivo con touch /nota, write /nota hola mundo y cat /nota.|'
    'compare|Comparación de políticas|Compara las líneas MINIOS_BENCH_RUN de FCFS, Round Robin y Lottery. resp mide la primera respuesta y turn el tiempo hasta terminar, en ticks.|MINIOS_SCHED_COMPARE_OK'
    'sync|Sincronización con mutex|Tres tareas se turnan un mutex. Busca MINIOS_SYNC_OK y counter=12.|MINIOS_SYNC_OK'
    'deadlock|Detección de un interbloqueo|Dos tareas quedan esperando el mutex de la otra. Busca MINIOS_DEADLOCK_CYCLE y MINIOS_DEADLOCK_OK.|MINIOS_DEADLOCK_OK'
    'observe|Monitor de tareas|Observa las instantáneas y los cambios de estado de dos tareas. Busca MINIOS_OBSERVE_OK.|MINIOS_OBSERVE_OK'
    'threads|Hilos de usuario|Dos hilos comparten datos y tienen pilas separadas. Busca MINIOS_USER_THREADS_OK.|MINIOS_USER_THREADS_OK'
    'syscalls|Llamadas al sistema|Cuando aparezca MINIOS_SYSCALL_INPUT_READY, pulsa Z. Luego busca MINIOS_SYSCALL_OK.|MINIOS_SYSCALL_OK'
    'user_mode|Modo usuario|Observa una llamada desde CPL 3 y la recuperación de fallos de usuario. Busca MINIOS_USER_CALL_OK y MINIOS_USER_FAULT_OK.|MINIOS_USER_FAULT_OK'
    'context|Cambio de contexto|Dos tareas alternan turnos y conservan sus registros. Busca MINIOS_CONTEXT_OK.|MINIOS_CONTEXT_OK'
    'cooperative|Planificación cooperativa|Las tareas ceden el turno, se bloquean y despiertan. Busca MINIOS_SCHED_COOP_OK.|MINIOS_SCHED_COOP_OK'
    'preemptive|Preempción por temporizador|El temporizador interrumpe una tarea que no cede el turno. Busca MINIOS_PREEMPT_OK.|MINIOS_PREEMPT_OK'
    'protection|Permisos de memoria|Observa el diagnóstico de un acceso contrario a los permisos de página.|FATAL Excepción temprana irrecuperable'
    'nmi|Interrupción no enmascarable|Observa el diagnóstico de una NMI provocada por la prueba.|FATAL Excepción temprana irrecuperable'
    'page_fault|Fallo de página|Observa el diagnóstico de un fallo de página provocado por la prueba.|FATAL Excepción temprana irrecuperable'
)

while true; do
    printf '\nMiniOS · Bootloader UEFI propio\n'
    printf 'Empieza por 1 para verificar el arranque o por 2 para usar la consola.\n\n'
    for index in "${!modes[@]}"; do
        IFS='|' read -r mode title guide end_marker <<< "${modes[index]}"
        printf '%2d) %-12s %s\n' "$((index + 1))" "$mode" "$title"
    done
    printf ' 0) Salir\n\n'
    read -r -p 'Elige un modo [1]: ' choice || exit 0

    case ${choice:-1} in
        0) exit 0 ;;
        [1-9]|1[0-5]) index=$((${choice:-1} - 1)) ;;
        *) printf 'Elige un número del 0 al %d.\n' "${#modes[@]}"; continue ;;
    esac

    IFS='|' read -r mode title guide end_marker <<< "${modes[index]}"
    printf '\nModo de MiniOS: %s (%s)\n%s\n' "$title" "$mode" "$guide"
    printf 'Pulsa Ctrl+C para cerrar QEMU y volver al menú.\n'
    printf 'Preparando el modo %s...\n' "$mode"

    if ! mkdir -p -- "$build_dir"; then
        continue
    fi
    build_log="$build_dir/menu-build.log"
    if ! { make "BUILD_DIR=$build_dir" configure bootloader-custom &&
        cmake --build "$build_dir" --target "kernel_$mode"; } > "$build_log" 2>&1; then
        printf 'No se pudo preparar el modo %s.\n' "$mode" >&2
        cat -- "$build_log" >&2
        continue
    fi

    # QEMU y el runner reciben Ctrl+C; el menú conserva el bucle de selección.
    trap ':' INT
    if [[ -z $end_marker ]]; then
        python3 boot/custom/run.py --build-dir "$build_dir" --mode "$mode"
        result=$?
    else
        python3 boot/custom/run.py --build-dir "$build_dir" --mode "$mode" |
            awk -v marker="$end_marker" '
                {
                    print
                    clean = $0
                    gsub(/\033\[[0-9;]*m/, "", clean)
                    if (!shown && index(clean, marker) == 1) {
                        print ""
                        print "Fin de la prueba. Pulsa Ctrl+C para volver al menú."
                        shown = 1
                    }
                    fflush()
                }
            '
        result=${PIPESTATUS[0]}
    fi
    trap - INT
    if ((result != 0 && result != 130)); then
        printf 'El modo %s terminó con código %d.\n' "$mode" "$result" >&2
    fi
done
