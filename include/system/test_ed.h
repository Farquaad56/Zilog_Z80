#ifndef TEST_ED_H
#define TEST_ED_H

#include "test_runner.h"
#include "cpu/z80.h"
#include "cpu/z80_ops.h"
#include "cpu/z80_cb.h"
#include "cpu/z80_ed.h"
#include "cpu/z80_dd.h"
#include "cpu/z80_fd.h"

// Forward declarations
int z80_exec_ed(Z80* cpu);
int z80_exec_dd(Z80* cpu);

#endif // TEST_ED_H