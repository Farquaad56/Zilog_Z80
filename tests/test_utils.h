// ============================================================================
// Utilitaires pour tests ZEXALL/ZEXDOC — Mémoire de test + helpers CPU
// ============================================================================

#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <cstdint>
#include <cstring>
#include "../include/cpu/z80.h"

// ============================================================================
// Mémoire globale pour tests (approche simple avec pointeur global)
// ============================================================================

class TestMemory {
public:
    uint8_t data[65536];
    
    TestMemory() {
        memset(data, 0, sizeof(data));
    }
    
    uint8_t read(uint16_t addr) const {
        return data[addr];
    }
    
    void write(uint16_t addr, uint8_t val) {
        data[addr] = val;
    }
};

// Pointeur global pour la mémoire de test — DOIT pointer vers la variable du test, pas une copie
extern TestMemory* g_test_mem_ptr;

inline uint8_t test_cb_read(uint16_t addr) {
    return g_test_mem_ptr ? g_test_mem_ptr->read(addr) : 0;
}

inline void test_cb_write(uint16_t addr, uint8_t val) {
    if (g_test_mem_ptr) g_test_mem_ptr->write(addr, val);
}

// Bug FIX : setup_cpu_with_memory doit passer le POINTEUR vers mem, pas une copie.
// Sinon les écritures du test dans mem.data[] ne sont pas visibles via g_test_mem_ptr.
inline void setup_cpu_with_memory(Z80* cpu, TestMemory* mem) {
    g_test_mem_ptr = mem;  // mem est déjà un pointeur passé par init_test_cpu
    cpu->mem_read_fn = test_cb_read;
    cpu->mem_write_fn = test_cb_write;
    // I/O callback par défaut retourne 0
    cpu->io_read_fn = [](uint16_t /*port*/) -> uint8_t { return 0; };
    cpu->io_write_fn = [](uint16_t /*port*/, uint8_t /*val*/) {};
}

// Helper pour sauvegarder/restaurer les registres
inline void save_registers(Z80* cpu, uint16_t& saved_af, uint16_t& saved_bc, 
                           uint16_t& saved_de, uint16_t& saved_hl) {
    saved_af = cpu->AF;
    saved_bc = cpu->BC;
    saved_de = cpu->DE;
    saved_hl = cpu->HL;
}

inline void restore_registers(Z80* cpu, uint16_t saved_af, uint16_t saved_bc,
                              uint16_t saved_de, uint16_t saved_hl) {
    cpu->AF = saved_af;
    cpu->BC = saved_bc;
    cpu->DE = saved_de;
    cpu->HL = saved_hl;
}

#endif // TEST_UTILS_H