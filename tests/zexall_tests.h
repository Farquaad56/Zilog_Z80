// ============================================================================
// Framework de tests ZEXALL/ZEXDOC pour émulateur Z80
// ============================================================================
// Ce framework teste tous les opcodes Z80 avec toutes les combinaisons
// possibles de flags et de registres, similaire aux ROMs officielles ZEXALL
// et ZEXDOC de Zilog.
// ============================================================================

#ifndef ZEXALL_TESTS_H
#define ZEXALL_TESTS_H

#include <iomanip>
#include <iostream>
#include <string>
#include <functional>
#include <vector>
#include <cstdint>
#include "../include/cpu/z80.h"
#include "test_utils.h"

// ============================================================================
// Framework de test (similaire à test_runner.h original)
// ============================================================================

extern int zex_tests_passed;
extern int zex_tests_failed;

#define ZEX_ASSERT_EQ(val, expected, msg) \
    do { \
        int __v = static_cast<int>(val); \
        int __e = static_cast<int>(expected); \
        if (__v != __e) { \
            std::cerr << "  [FAIL] " << msg << " : attendu " << __e \
                      << ", obtenu " << __v << " (0x" << std::hex << std::setw(2) << std::setfill('0') << __v << std::dec << ")" << std::endl; \
            zex_tests_failed++; \
        } else { \
            zex_tests_passed++; \
        } \
    } while(0)

#define ZEX_ASSERT_TRUE(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "  [FAIL] " << msg << std::endl; \
            zex_tests_failed++; \
        } else { \
            zex_tests_passed++; \
        } \
    } while(0)

#define ZEX_ASSERT_FALSE(cond, msg) \
    do { \
        if ((cond)) { \
            std::cerr << "  [FAIL] " << msg << std::endl; \
            zex_tests_failed++; \
        } else { \
            zex_tests_passed++; \
        } \
    } while(0)

typedef std::function<void()> test_func;

class ZexTestSuite {
public:
    std::string name;
    std::vector<test_func> tests;
    
    ZexTestSuite(const std::string& n) : name(n) {}
    
    void add(test_func t) {
        tests.push_back(t);
    }
    
    void run() {
        std::cout << "\n========== " << name << " ==========" << std::endl;
        for (auto& t : tests) {
            t();
        }
    }
};

inline void zex_print_summary() {
    std::cout << "\n================================" << std::endl;
    std::cout << "Résultats ZEXALL : " << zex_tests_passed << " passés, " 
              << zex_tests_failed << " échoués" << std::endl;
    if (zex_tests_failed == 0) {
        std::cout << "TOUS LES TESTS ZEXALL ONT REUSSI !" << std::endl;
    } else {
        std::cout << "CERTAINS TESTS ZEXALL ONT ECHOUE." << std::endl;
    }
    std::cout << "================================" << std::endl;
}

// ============================================================================
// Helpers pour tests Z80
// ============================================================================

/**
 * Initialiser un CPU Z80 avec une mémoire de test.
 */
inline void init_test_cpu(Z80* cpu, TestMemory* mem) {
    z80_init(cpu);
    setup_cpu_with_memory(cpu, mem);
}

/**
 * Exécuter un seul opcode et retourner les cycles.
 */
inline int execute_opcode(Z80* cpu) {
    return z80_step(cpu);
}

/**
 * Vérifier les flags après une instruction.
 */
inline void check_flags(Z80* cpu, uint8_t expected_flags, const std::string& msg) {
    // Seul le carry peut être prédictible dans tous les cas
    ZEX_ASSERT_EQ(cpu->F, expected_flags, msg);
}

/**
 * Tester une instruction simple : écrire l'opcode en mémoire, exécuter, vérifier.
 */
inline void test_simple_instruction(uint16_t pc_addr, uint8_t opcode, 
                                    std::function<void(Z80*)> verify_fn) {
    Z80 cpu;
    TestMemory mem;
    init_test_cpu(&cpu, &mem);
    
    cpu.PC = pc_addr;
    mem.data[pc_addr] = opcode;
    
    execute_opcode(&cpu);
    
    if (verify_fn) {
        verify_fn(&cpu);
    }
}

// ============================================================================
// Déclarations des fonctions de test ZEXALL
// ============================================================================

// Tests fondamentaux
ZexTestSuite* create_zexall_basic_tests();
ZexTestSuite* create_zexall_ld_tests();
ZexTestSuite* create_zexall_arith_tests();
ZexTestSuite* create_zexall_bitmanip_tests();
ZexTestSuite* create_zexall_rotrot_tests();
ZexTestSuite* create_zexall_jump_tests();
ZexTestSuite* create_zexall_callret_tests();
ZexTestSuite* create_zexall_ppcontrol_tests();

// Tests préfixés
ZexTestSuite* create_zexall_cb_tests();
ZexTestSuite* create_zexall_ed_tests();
ZexTestSuite* create_zexall_dd_tests();
ZexTestSuite* create_zexall_fd_tests();

// Tests ZEXDOC (instructions documentées uniquement)
ZexTestSuite* create_zexdoc_tests();

#endif // ZEXALL_TESTS_H