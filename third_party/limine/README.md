# Interfaz de protocolo Limine

`limine.h` y `LICENSE` se conservan sin modificaciones desde limine-protocol, commit `3a0526b700e356f0eac1b71a77697b3fd1c707a3`. El protocolo usa licencia ISC; el texto legal y los comentarios originales de la dependencia no se traducen ni formatean.

Solo `kernel/arch/x86_64/src/boot/limine_adapter.cpp` incluye este header. El resto del kernel consume BootInfo. No se incorporó código de xv6.

El ejecutable EFI de Limine se descarga en `build/limine/` desde el release 12.9.3 y se verifica por SHA256. Su origen, miembro del archivo y checksum están en `boot/limine/artifacts.json`. No se guarda el binario en Git. El SHA verifica los bytes fijados; no se afirma haber verificado la firma GPG del release.

Origen: [limine-protocol](https://github.com/Limine-Bootloader/limine-protocol/tree/3a0526b700e356f0eac1b71a77697b3fd1c707a3). La dependencia existe para interoperar con el bootloader; las estructuras y lógica propias de MiniOS se implementan aparte.
