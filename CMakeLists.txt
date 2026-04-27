cmake_minimum_required(VERSION 3.10)
project(Emulator_CPU_Z80)

set(CMAKE_CXX_STANDARD 20)

# Répertoires d'inclusion
include_directories(include tests)

# Sources CPU Z80
set(CPU_SOURCES
    src/cpu/z80.cpp
    src/cpu/z80_ops.cpp
    src/cpu/z80_cb.cpp
    src/cpu/z80_ed.cpp
    src/cpu/z80_ddcb.cpp
    src/cpu/z80_dd.cpp
    src/cpu/z80_fd.cpp
)

# Sources Système (mémoire, BDOS)
set(SYSTEM_SOURCES
    src/system/memory.cpp
    src/system/z80_bdos.cpp
)

# Créer la bibliothèque Z80
add_library(z80_lib ${CPU_SOURCES} ${SYSTEM_SOURCES})

# Executable principal (tests ZEXALL/ZEXDOC)
add_executable(Emulator_CPU_Z80 
    main.cpp
    tests/test_utils.cpp
    tests/zexall_basic.cpp
    tests/zexall_ld.cpp
    tests/zexall_arith.cpp
    tests/zexall_bitmanip.cpp
    tests/zexall_jumps.cpp
    tests/zexall_cb.cpp
    tests/zexall_ed.cpp
    tests/zexall_dd.cpp
    tests/zexall_fd.cpp
    tests/zexall_zexdoc_stub.cpp
)

# Lier la bibliothèque
target_link_libraries(Emulator_CPU_Z80 z80_lib)