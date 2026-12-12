cmake_minimum_required(VERSION 3.16)
project(MiniOS LANGUAGES CXX ASM)

# Las comprobaciones de headers son locales; el kernel tiene flags freestanding propios.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Las comprobaciones de contratos requieren GCC o Clang")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    message(FATAL_ERROR "Las comprobaciones del ABI de arranque requieren un equipo x86-64")
endif()

set(public_include_roots
    shared/include
    kernel/arch/x86_64/include
    kernel/core/include
    kernel/debug/include
    kernel/process/include
    kernel/scheduler/include
    kernel/memory/include
    kernel/sync/include
    kernel/syscall/include
    kernel/ipc/include
    kernel/fs/include
    kernel/deadlock/include
    kernel/monitor/include
    kernel/drivers/timer/include
    kernel/drivers/terminal/include
)

add_library(minios_contracts INTERFACE)
target_include_directories(minios_contracts INTERFACE ${public_include_roots})

set(public_headers)
foreach(include_root IN LISTS public_include_roots)
    file(GLOB_RECURSE module_headers CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/${include_root}/*.hpp")
    list(APPEND public_headers ${module_headers})
endforeach()
set(header_checks)
foreach(header IN LISTS public_headers)
    file(RELATIVE_PATH relative_header "${CMAKE_CURRENT_SOURCE_DIR}" "${header}")
    string(MAKE_C_IDENTIFIER "${relative_header}" check_name)
    set(check_source "${CMAKE_CURRENT_BINARY_DIR}/header_checks/${check_name}.cpp")
    file(GENERATE OUTPUT "${check_source}" CONTENT "#include \"${header}\"\n")
    list(APPEND header_checks "${check_source}")
endforeach()

add_library(contract_checks OBJECT tests/contracts/boot_contract.cpp ${header_checks})
target_link_libraries(contract_checks PRIVATE minios_contracts)
target_compile_options(contract_checks PRIVATE
    -Wall -Wextra -Wpedantic -ffreestanding -fno-exceptions -fno-rtti -mno-red-zone
)

# Estos grupos no generan binarios hasta implementar sus respectivos toolchains.
add_custom_target(kernel-foundation DEPENDS contract_checks)
add_custom_target(bootloader-foundation
    COMMAND ${CMAKE_COMMAND} -E echo "Bootloader sin implementar: consultar docs/boot/boot_protocol.md")
add_custom_target(user-foundation
    COMMAND ${CMAKE_COMMAND} -E echo "ABI de usuario y programas sin implementar")

# Genera el encabezado de artefactos de fetch desde fetch/*.txt antes de compilar el kernel.
set(fetch_assets_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(fetch_assets_header "${fetch_assets_dir}/minios_fetch_assets.hpp")
file(GLOB fetch_asset_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/fetch/*.txt")
add_custom_command(OUTPUT "${fetch_assets_header}"
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate-fetch.py"
        --fetch-dir "${CMAKE_CURRENT_SOURCE_DIR}/fetch"
        --output "${fetch_assets_header}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate-fetch.py" ${fetch_asset_files}
    VERBATIM)
add_custom_target(fetch_assets_header DEPENDS "${fetch_assets_header}")

# El compilador nativo x86-64 emite el ELF freestanding; no enlaza libc/libstdc++.
set(kernel_sources
    kernel/arch/x86_64/src/boot/entry.S
    kernel/arch/x86_64/src/boot/limine_adapter.cpp
    kernel/arch/x86_64/src/gdt/gdt.S
    kernel/arch/x86_64/src/gdt/gdt.cpp
    kernel/arch/x86_64/src/interrupts/verify_irq.S
    kernel/arch/x86_64/src/interrupts/irq.S
    kernel/arch/x86_64/src/interrupts/pic_pit.cpp
    kernel/drivers/timer/src/timer.cpp
    kernel/arch/x86_64/src/interrupts/early_exceptions.S
    kernel/arch/x86_64/src/interrupts/early_exceptions.cpp
    kernel/memory/physical/physical.cpp
    kernel/arch/x86_64/src/paging/paging.cpp
    kernel/arch/x86_64/src/paging/activate.S
    kernel/arch/x86_64/src/cpu/context.cpp
    kernel/arch/x86_64/src/user/user_mode.cpp
    kernel/arch/x86_64/src/user/user_entry.S
    kernel/arch/x86_64/src/cpu/context.S
    kernel/core/src/memory_boot.cpp
    kernel/core/src/kernel_entry.cpp
    kernel/core/src/boot_validation.cpp
    kernel/core/src/runtime.cpp
    kernel/core/src/panic.cpp
    kernel/debug/src/log.cpp
    kernel/drivers/terminal/src/serial.cpp
)
foreach(mode IN ITEMS normal bad_magic bad_map exception protection nmi page_fault context cooperative preemptive user_mode observe threads syscalls shell sync deadlock compare)
    set(test_mode 0)
    if(mode STREQUAL "bad_magic")
        set(test_mode 1)
    elseif(mode STREQUAL "bad_map")
        set(test_mode 2)
    elseif(mode STREQUAL "exception")
        set(test_mode 3)
    elseif(mode STREQUAL "protection")
        set(test_mode 4)
    elseif(mode STREQUAL "nmi")
        set(test_mode 5)
    elseif(mode STREQUAL "page_fault")
        set(test_mode 6)
    elseif(mode STREQUAL "context")
        set(test_mode 7)
    elseif(mode STREQUAL "cooperative")
        set(test_mode 8)
    elseif(mode STREQUAL "preemptive")
        set(test_mode 9)
    elseif(mode STREQUAL "user_mode")
        set(test_mode 10)
    elseif(mode STREQUAL "observe")
        set(test_mode 11)
    elseif(mode STREQUAL "threads")
        set(test_mode 12)
    elseif(mode STREQUAL "syscalls")
        set(test_mode 13)
    elseif(mode STREQUAL "shell")
        set(test_mode 14)
    elseif(mode STREQUAL "sync")
        set(test_mode 15)
    elseif(mode STREQUAL "deadlock")
        set(test_mode 16)
    elseif(mode STREQUAL "compare")
        set(test_mode 17)
    endif()
    add_executable(kernel_${mode} ${kernel_sources})
    if(mode STREQUAL "normal")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/fetch_banner.cpp)
        target_include_directories(kernel_${mode} PRIVATE "${fetch_assets_dir}")
        add_dependencies(kernel_${mode} fetch_assets_header)
    endif()
    if(mode STREQUAL "context")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/context_demo.cpp
            kernel/arch/x86_64/src/cpu/verify_context.S)
    endif()
    if(mode STREQUAL "cooperative" OR mode STREQUAL "preemptive")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/scheduler_demo.cpp
            kernel/arch/x86_64/src/interrupts/verify_preemption.S
            kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/policies/round_robin.cpp kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp kernel/scheduler/src/runtime.cpp)
    endif()
    if(mode STREQUAL "observe")
        target_sources(kernel_${mode} PRIVATE benchmarks/scheduler/observation_demo.cpp
            kernel/monitor/src/snapshot.cpp kernel/monitor/src/output.cpp
            kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/policies/round_robin.cpp kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp kernel/scheduler/src/runtime.cpp)
        target_include_directories(kernel_${mode} PRIVATE benchmarks/scheduler)
    endif()
    if(mode STREQUAL "threads")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/thread_demo.cpp
            user/programs/demos/shared_threads.S kernel/process/src/process.cpp
            kernel/scheduler/src/scheduler.cpp kernel/scheduler/src/runtime.cpp
            kernel/scheduler/src/policies/round_robin.cpp kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp)
    endif()
    if(mode STREQUAL "syscalls")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/syscall_demo.cpp
            user/programs/demos/syscalls.S kernel/syscall/src/dispatch.cpp
            kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/runtime.cpp kernel/scheduler/src/policies/round_robin.cpp kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp)
    endif()
    if(mode STREQUAL "shell")
        configure_file(user/shell/image.S.in "${CMAKE_CURRENT_BINARY_DIR}/user-shell-image.S" @ONLY)
        set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/user-shell-image.S" PROPERTIES
            OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/user-shell.bin")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/shell_demo.cpp
            kernel/core/src/fetch_banner.cpp
            "${CMAKE_CURRENT_BINARY_DIR}/user-shell-image.S" kernel/syscall/src/dispatch.cpp
            kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/runtime.cpp kernel/scheduler/src/policies/round_robin.cpp
            kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp)
        target_include_directories(kernel_${mode} PRIVATE "${fetch_assets_dir}")
        add_dependencies(kernel_${mode} fetch_assets_header)
    endif()
    if(mode STREQUAL "sync")
        target_sources(kernel_${mode} PRIVATE benchmarks/synchronization/contention_demo.cpp
            kernel/sync/src/mutex.cpp kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/runtime.cpp kernel/scheduler/src/policies/round_robin.cpp
            kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp)
        target_include_directories(kernel_${mode} PRIVATE benchmarks/synchronization)
    endif()
    if(mode STREQUAL "deadlock")
        target_sources(kernel_${mode} PRIVATE benchmarks/synchronization/deadlock_demo.cpp
            kernel/deadlock/src/detector.cpp kernel/sync/src/mutex.cpp
            kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/runtime.cpp kernel/scheduler/src/policies/round_robin.cpp
            kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp)
        target_include_directories(kernel_${mode} PRIVATE benchmarks/synchronization)
    endif()
    if(mode STREQUAL "compare")
        target_sources(kernel_${mode} PRIVATE benchmarks/scheduler/comparison_demo.cpp
            kernel/process/src/process.cpp kernel/scheduler/src/scheduler.cpp
            kernel/scheduler/src/runtime.cpp kernel/scheduler/src/policies/round_robin.cpp
            kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp)
        target_include_directories(kernel_${mode} PRIVATE benchmarks/scheduler)
    endif()
    if(mode STREQUAL "user_mode")
        target_sources(kernel_${mode} PRIVATE kernel/core/src/user_demo.cpp
            user/programs/demos/user_entry.S)
    endif()
    set_target_properties(kernel_${mode} PROPERTIES
        OUTPUT_NAME "kernel-${mode}" SUFFIX ".elf"
        LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld")
    target_link_libraries(kernel_${mode} PRIVATE minios_contracts)
    target_include_directories(kernel_${mode} PRIVATE third_party/limine)
    target_compile_definitions(kernel_${mode} PRIVATE MINIOS_BOOT_TEST_MODE=${test_mode})
    target_compile_options(kernel_${mode} PRIVATE
        -Wall -Wextra -Wpedantic -ffreestanding -fno-exceptions -fno-rtti
        -fno-stack-protector -fno-pie -march=x86-64 -mtune=generic
        -mno-red-zone -mcmodel=kernel
        -mgeneral-regs-only -fno-unwind-tables -fno-asynchronous-unwind-tables
        -fno-builtin -O2 -g)
    target_link_options(kernel_${mode} PRIVATE
        -nostdlib -static -no-pie "-Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/linker.ld"
        -Wl,-z,max-page-size=0x1000 -Wl,--build-id=none)
endforeach()

add_executable(boot_validation_tests tests/contracts/boot_validation.cpp
    kernel/core/src/boot_validation.cpp)
target_link_libraries(boot_validation_tests PRIVATE minios_contracts)
target_compile_options(boot_validation_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
enable_testing()
add_test(NAME boot_validation COMMAND boot_validation_tests)

add_executable(physical_tests tests/memory/physical.cpp kernel/memory/physical/physical.cpp)
add_executable(paging_tests tests/memory/paging.cpp kernel/arch/x86_64/src/paging/paging.cpp)
foreach(test_target IN ITEMS physical_tests paging_tests)
    target_link_libraries(${test_target} PRIVATE minios_contracts)
    target_compile_options(${test_target} PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
endforeach()
add_test(NAME physical_allocator COMMAND physical_tests)
add_test(NAME page_tables COMMAND paging_tests)

# Cada suite host nueva debe añadirse a este objetivo antes de ejecutar CTest.
add_custom_target(host_checks DEPENDS
    contract_checks fetch_assets_header boot_validation_tests physical_tests paging_tests)

add_executable(debug_log_style_tests tests/debug/log_style.cpp kernel/debug/src/log.cpp)
target_link_libraries(debug_log_style_tests PRIVATE minios_contracts)
target_compile_options(debug_log_style_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME debug_log_style COMMAND debug_log_style_tests)
add_dependencies(host_checks debug_log_style_tests)

add_executable(process_lifecycle_tests
    tests/scheduler/process_lifecycle.cpp
    kernel/process/src/process.cpp
    kernel/arch/x86_64/src/cpu/context.cpp kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(process_lifecycle_tests PRIVATE minios_contracts)
target_compile_options(process_lifecycle_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME process_lifecycle COMMAND process_lifecycle_tests)
add_dependencies(host_checks process_lifecycle_tests)

add_executable(scheduler_rr_tests
    tests/scheduler/scheduler_rr.cpp
    kernel/scheduler/src/scheduler.cpp
    kernel/scheduler/src/policies/round_robin.cpp
    kernel/scheduler/src/policies/fcfs.cpp
    kernel/scheduler/src/policies/lottery.cpp
    kernel/process/src/process.cpp
    kernel/arch/x86_64/src/cpu/context.cpp kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(scheduler_rr_tests PRIVATE minios_contracts)
target_compile_options(scheduler_rr_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME scheduler_rr COMMAND scheduler_rr_tests)
add_dependencies(host_checks scheduler_rr_tests)

add_executable(fcfs_policy_tests
    tests/scheduler/fcfs_policy.cpp
    kernel/scheduler/src/scheduler.cpp
    kernel/scheduler/src/policies/round_robin.cpp
    kernel/scheduler/src/policies/fcfs.cpp
    kernel/scheduler/src/policies/lottery.cpp
    kernel/process/src/process.cpp
    kernel/arch/x86_64/src/cpu/context.cpp kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(fcfs_policy_tests PRIVATE minios_contracts)
target_compile_options(fcfs_policy_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME fcfs_policy COMMAND fcfs_policy_tests)
add_dependencies(host_checks fcfs_policy_tests)

add_executable(context_prepare_tests tests/integration/context_prepare.cpp
    kernel/arch/x86_64/src/cpu/context.cpp kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(context_prepare_tests PRIVATE minios_contracts)
target_compile_options(context_prepare_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME context_prepare COMMAND context_prepare_tests)
add_dependencies(host_checks context_prepare_tests)

add_executable(kernel_task_tests tests/integration/kernel_task.cpp
    kernel/process/src/process.cpp kernel/arch/x86_64/src/cpu/context.cpp
    kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(kernel_task_tests PRIVATE minios_contracts)
target_compile_options(kernel_task_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME kernel_task COMMAND kernel_task_tests)
add_dependencies(host_checks kernel_task_tests)

add_executable(user_abi_tests tests/syscall/user_abi.cpp)
target_link_libraries(user_abi_tests PRIVATE minios_contracts)
target_compile_options(user_abi_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME user_abi COMMAND user_abi_tests)
add_dependencies(host_checks user_abi_tests)

add_executable(monitor_snapshot_tests tests/monitor/snapshot.cpp
    kernel/monitor/src/snapshot.cpp kernel/monitor/src/output.cpp
    kernel/memory/physical/physical.cpp kernel/process/src/process.cpp
    kernel/scheduler/src/scheduler.cpp kernel/scheduler/src/policies/round_robin.cpp
    kernel/scheduler/src/policies/fcfs.cpp kernel/scheduler/src/policies/lottery.cpp
    kernel/arch/x86_64/src/cpu/context.cpp kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(monitor_snapshot_tests PRIVATE minios_contracts)
target_compile_options(monitor_snapshot_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME monitor_snapshot COMMAND monitor_snapshot_tests)
add_dependencies(host_checks monitor_snapshot_tests)

foreach(process_target IN ITEMS kernel_cooperative kernel_preemptive kernel_observe kernel_threads kernel_syscalls kernel_shell kernel_sync kernel_deadlock kernel_compare
    process_lifecycle_tests scheduler_rr_tests fcfs_policy_tests kernel_task_tests monitor_snapshot_tests)
    target_sources(${process_target} PRIVATE kernel/process/src/pcb.cpp kernel/memory/virtual/user_space.cpp)
    get_target_property(process_sources ${process_target} SOURCES)
    if(NOT "kernel/arch/x86_64/src/paging/paging.cpp" IN_LIST process_sources)
        target_sources(${process_target} PRIVATE kernel/arch/x86_64/src/paging/paging.cpp)
    endif()
endforeach()

add_executable(process_resources_tests tests/process/resources.cpp
    kernel/process/src/process.cpp kernel/process/src/pcb.cpp kernel/memory/virtual/user_space.cpp
    kernel/arch/x86_64/src/paging/paging.cpp kernel/arch/x86_64/src/cpu/context.cpp
    kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(process_resources_tests PRIVATE minios_contracts)
target_compile_options(process_resources_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME process_resources COMMAND process_resources_tests)
add_dependencies(host_checks process_resources_tests)

add_library(user_api_checks OBJECT tests/syscall/user_api_compile.cpp)
target_include_directories(user_api_checks PRIVATE shared/include user/include)
target_compile_options(user_api_checks PRIVATE -Wall -Wextra -Wpedantic -ffreestanding
    -fno-exceptions -fno-rtti -mno-red-zone)
add_dependencies(host_checks user_api_checks)

add_executable(syscall_dispatch_tests tests/syscall/dispatch.cpp kernel/syscall/src/dispatch.cpp
    kernel/memory/physical/physical.cpp
    kernel/process/src/process.cpp kernel/process/src/pcb.cpp kernel/memory/virtual/user_space.cpp
    kernel/arch/x86_64/src/paging/paging.cpp kernel/arch/x86_64/src/cpu/context.cpp
    kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(syscall_dispatch_tests PRIVATE minios_contracts)
target_compile_options(syscall_dispatch_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME syscall_dispatch COMMAND syscall_dispatch_tests)
add_dependencies(host_checks syscall_dispatch_tests)

add_executable(sync_mutex_tests
    tests/sync/mutex_basic.cpp
    kernel/sync/src/mutex.cpp
    kernel/process/src/process.cpp
    kernel/process/src/pcb.cpp
    kernel/memory/virtual/user_space.cpp
    kernel/arch/x86_64/src/paging/paging.cpp
    kernel/arch/x86_64/src/cpu/context.cpp
    kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(sync_mutex_tests PRIVATE minios_contracts)
target_compile_options(sync_mutex_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME sync_mutex COMMAND sync_mutex_tests)
add_dependencies(host_checks sync_mutex_tests)

add_executable(deadlock_detect_tests
    tests/sync/deadlock_detect.cpp
    kernel/deadlock/src/detector.cpp
    kernel/sync/src/mutex.cpp
    kernel/process/src/process.cpp
    kernel/process/src/pcb.cpp
    kernel/memory/virtual/user_space.cpp
    kernel/arch/x86_64/src/paging/paging.cpp
    kernel/arch/x86_64/src/cpu/context.cpp
    kernel/arch/x86_64/src/cpu/context.S)
target_link_libraries(deadlock_detect_tests PRIVATE minios_contracts)
target_compile_options(deadlock_detect_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME deadlock_detect COMMAND deadlock_detect_tests)
add_dependencies(host_checks deadlock_detect_tests)

# Shell de usuario nativa freestanding, con layout fijo del perfil B5; no usa libc.
add_executable(user_shell user/shell/start.S user/shell/main.cpp user/shell/input.cpp
    user/runtime/memory.cpp)
target_include_directories(user_shell PRIVATE shared/include user/include)
target_compile_options(user_shell PRIVATE -Wall -Wextra -Wpedantic -ffreestanding
    -fno-exceptions -fno-rtti -fno-stack-protector -fno-pie -fno-builtin
    -march=x86-64 -mtune=generic -mno-red-zone -mgeneral-regs-only -mcmodel=small
    -fno-unwind-tables -fno-asynchronous-unwind-tables -Os -g)
target_link_options(user_shell PRIVATE -nostdlib -static -no-pie
    "-Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/user/shell/linker.ld"
    -Wl,-z,max-page-size=0x1000 -Wl,--build-id=none)
set_target_properties(user_shell PROPERTIES OUTPUT_NAME "user-shell" SUFFIX ".elf"
    LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/user/shell/linker.ld")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/user-shell.bin"
    COMMAND ${CMAKE_OBJCOPY} -O binary --only-section=.text --only-section=.rodata
        $<TARGET_FILE:user_shell> "${CMAKE_CURRENT_BINARY_DIR}/user-shell.bin"
    DEPENDS user_shell VERBATIM)
add_custom_target(user_shell_image DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/user-shell.bin")

add_dependencies(kernel_shell user_shell_image)
add_dependencies(host_checks user_shell_image)
add_executable(shell_input_tests tests/integration/shell_input.cpp user/shell/input.cpp)
target_compile_options(shell_input_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME shell_input COMMAND shell_input_tests)
add_dependencies(host_checks shell_input_tests)

set(fs_sources kernel/fs/vfs/vfs.cpp kernel/fs/ramfs/volume.cpp)
foreach(fs_target IN ITEMS kernel_syscalls kernel_shell syscall_dispatch_tests)
    target_sources(${fs_target} PRIVATE ${fs_sources} kernel/sync/src/mutex.cpp)
endforeach()
add_executable(ramfs_tests tests/fs/ramfs.cpp ${fs_sources})
target_link_libraries(ramfs_tests PRIVATE minios_contracts)
target_compile_options(ramfs_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME ramfs COMMAND ramfs_tests)
add_dependencies(host_checks ramfs_tests)
