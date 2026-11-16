# Runbook D3: Integración y Paridad de Rutas de Arranque

## 1. Objetivo
Demostrar que el kernel de MiniOS arranca exitosamente tanto por la ruta Limine (A1) como por el bootloader UEFI propio (D1+D2), recibiendo un contrato `BootInfo` equivalente.

## 2. Instrucciones de Ejecución
*   **Ruta Limine:** `make run`
*   **Ruta Custom:** `make run-custom`

## 3. Pruebas de Paridad (Logs de COM1)

### 3.1. Arranque Exitoso vía Limine
```text
[TODO: OS-A, por favor compilar con 'make run' y pegar el log aquí confirmando MINIOS_BOOT_OK]