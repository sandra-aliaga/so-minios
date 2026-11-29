#pragma once

// Declaraciones mínimas del firmware UEFI que necesita el loader propio.
// No se usa gnu-efi ni un SDK externo: ADR-015 explica la decisión.
//
// Cuidado al ampliar las tablas: sus campos son punteros a función en un orden
// fijo. Omitir una ranura desplaza todas las siguientes y las llamadas fallan
// en silencio, devolviendo errores sin relación con la función invocada.

#include <stdint.h>

typedef uint64_t EfiStatus;
typedef void* EfiHandle;
typedef uint16_t EfiChar16;

#define kEfiSuccess 0ULL
#define kEfiInvalidParameter 0x8000000000000002ULL
#define kEfiBufferTooSmall 0x8000000000000005ULL

// Tipos de asignación y de memoria usados por el loader.
#define kEfiAllocateAnyPages 0
#define kEfiLoaderCode 1
#define kEfiLoaderData 2
#define kEfiBootServicesCode 3
#define kEfiBootServicesData 4
#define kEfiConventionalMemory 7
#define kEfiAcpiReclaimMemory 9
#define kEfiAcpiMemoryNvs 10

#define kEfiFileModeRead 1ULL

typedef struct {
    uint32_t data1;
    uint16_t data2;
    uint16_t data3;
    uint8_t data4[8];
} EfiGuid;

typedef struct {
    uint64_t signature;
    uint32_t revision;
    uint32_t header_size;
    uint32_t crc32;
    uint32_t reserved;
} EfiTableHeader;

typedef struct {
    EfiStatus (*Reset)(void* self, uint8_t extended);
    EfiStatus (*OutputString)(void* self, EfiChar16* text);
    void* TestString;
    void* QueryMode;
    void* SetMode;
    void* SetAttribute;
    EfiStatus (*ClearScreen)(void* self);
    void* SetCursorPosition;
    void* EnableCursor;
    void* Mode;
} EfiSimpleTextOutputProtocol;

typedef struct {
    uint32_t type;
    uint32_t pad;
    uint64_t physical_start;
    uint64_t virtual_start;
    uint64_t pages;
    uint64_t attribute;
} EfiMemoryDescriptor;

// Orden exacto de la tabla de servicios de arranque de la especificación 2.10.
typedef struct {
    EfiTableHeader hdr;
    void* RaiseTpl;
    void* RestoreTpl;
    EfiStatus (*AllocatePages)(uint32_t type, uint32_t memory_type, uint64_t pages,
                               uint64_t* memory);
    EfiStatus (*FreePages)(uint64_t memory, uint64_t pages);
    EfiStatus (*GetMemoryMap)(uint64_t* size, EfiMemoryDescriptor* map, uint64_t* key,
                              uint64_t* descriptor_size, uint32_t* descriptor_version);
    EfiStatus (*AllocatePool)(uint32_t pool_type, uint64_t size, void** buffer);
    EfiStatus (*FreePool)(void* buffer);
    void* CreateEvent;
    void* SetTimer;
    void* WaitForEvent;
    void* SignalEvent;
    void* CloseEvent;
    void* CheckEvent;
    void* InstallProtocolInterface;
    void* ReinstallProtocolInterface;
    void* UninstallProtocolInterface;
    EfiStatus (*HandleProtocol)(EfiHandle handle, const EfiGuid* protocol, void** interface);
    void* Reserved;
    void* RegisterProtocolNotify;
    void* LocateHandle;
    void* LocateDevicePath;
    void* InstallConfigurationTable;
    void* LoadImage;
    void* StartImage;
    void* Exit;
    void* UnloadImage;
    EfiStatus (*ExitBootServices)(EfiHandle image, uint64_t key);
    void* GetNextMonotonicCount;
    EfiStatus (*Stall)(uint64_t microseconds);
    void* SetWatchdogTimer;
    void* ConnectController;
    void* DisconnectController;
    void* OpenProtocol;
    void* CloseProtocol;
    void* OpenProtocolInformation;
    void* ProtocolsPerHandle;
    void* LocateHandleBuffer;
    void* LocateProtocol;
    void* InstallMultipleProtocolInterfaces;
    void* UninstallMultipleProtocolInterfaces;
    void* CalculateCrc32;
    void* CopyMem;
    void* SetMem;
    void* CreateEventEx;
} EfiBootServices;

typedef struct {
    EfiTableHeader hdr;
    EfiChar16* FirmwareVendor;
    uint32_t FirmwareRevision;
    EfiHandle ConsoleInHandle;
    void* ConIn;
    EfiHandle ConsoleOutHandle;
    EfiSimpleTextOutputProtocol* ConOut;
    EfiHandle StandardErrorHandle;
    void* StdErr;
    void* RuntimeServices;
    EfiBootServices* BootServices;
    uint64_t NumberOfTableEntries;
    void* ConfigurationTable;
} EfiSystemTable;

typedef struct {
    uint32_t Revision;
    EfiHandle ParentHandle;
    EfiSystemTable* SystemTable;
    EfiHandle DeviceHandle;
    void* FilePath;
    void* Reserved;
    uint32_t LoadOptionsSize;
    void* LoadOptions;
    void* ImageBase;
    uint64_t ImageSize;
    uint32_t ImageCodeType;
    uint32_t ImageDataType;
    void* Unload;
} EfiLoadedImageProtocol;

typedef struct EfiFileProtocol {
    uint64_t Revision;
    EfiStatus (*Open)(struct EfiFileProtocol* self, struct EfiFileProtocol** result,
                      EfiChar16* name, uint64_t mode, uint64_t attributes);
    EfiStatus (*Close)(struct EfiFileProtocol* self);
    void* Delete;
    EfiStatus (*Read)(struct EfiFileProtocol* self, uint64_t* size, void* buffer);
    void* Write;
    EfiStatus (*GetPosition)(struct EfiFileProtocol* self, uint64_t* position);
    EfiStatus (*SetPosition)(struct EfiFileProtocol* self, uint64_t position);
    void* GetInfo;
    void* SetInfo;
    void* Flush;
} EfiFileProtocol;

typedef struct {
    uint64_t Revision;
    EfiStatus (*OpenVolume)(void* self, EfiFileProtocol** root);
} EfiSimpleFileSystemProtocol;

extern const EfiGuid kLoadedImageGuid;
extern const EfiGuid kSimpleFileSystemGuid;
