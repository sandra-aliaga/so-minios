cmake_minimum_required(VERSION 3.16)
project(MiniOS LANGUAGES CXX)

# La compilación local solo valida declaraciones; no genera un kernel.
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
    kernel/deadlock/include
    kernel/monitor/include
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
