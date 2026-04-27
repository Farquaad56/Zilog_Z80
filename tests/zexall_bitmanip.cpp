// ============================================================================
// Tests ZEXALL — Instructions de manipulation de bits (AND/OR/XOR)
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Test: AND r / AND (HL)
// ============================================================================

void test_zex_and() {
    std::cout << "\n--- ZEXALL: AND r ---" << std::endl;
    
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.B = static_cast<uint8_t>(b);
            mem.data[0x1000] = 0xA0;  // AND B
            
            execute_opcode(&cpu);
            
            uint8_t result = static_cast<uint8_t>(a & b);
            ZEX_ASSERT_EQ(cpu.A, result, "AND B résultat");
            
            // Flags AND : S,Z,PV=parité(result),H=1,N=0,C=0
            bool exp_z = (result == 0);
            bool exp_s = (result & 0x80) != 0;
            bool exp_h = true;  // AND toujours set H
            bool exp_c = false; // AND toujours efface C
            bool exp_pv = z80_parity(result);
            
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_Z) != 0, exp_z, "AND : flag Z");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_S) != 0, exp_s, "AND : flag S");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_H) != 0, exp_h, "AND : flag H=1");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_C) != 0, exp_c, "AND : flag C=0");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_PV) != 0, exp_pv, "AND : flag PV");
        }
    }
}

// ============================================================================
// Test: OR r / OR (HL)
// ============================================================================

void test_zex_or() {
    std::cout << "\n--- ZEXALL: OR r ---" << std::endl;
    
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.B = static_cast<uint8_t>(b);
            mem.data[0x1000] = 0xB0;  // OR B
            
            execute_opcode(&cpu);
            
            uint8_t result = static_cast<uint8_t>(a | b);
            ZEX_ASSERT_EQ(cpu.A, result, "OR B résultat");
            
            // Flags OR : S,Z,PV=parité(result),H=0,N=0,C=0
            bool exp_z = (result == 0);
            bool exp_s = (result & 0x80) != 0;
            bool exp_h = false;  // OR toujours efface H
            bool exp_c = false;  // OR toujours efface C
            bool exp_pv = z80_parity(result);
            
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_Z) != 0, exp_z, "OR : flag Z");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_S) != 0, exp_s, "OR : flag S");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_H) != 0, exp_h, "OR : flag H=0");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_C) != 0, exp_c, "OR : flag C=0");
        }
    }
}

// ============================================================================
// Test: XOR r / XOR (HL)
// ============================================================================

void test_zex_xor() {
    std::cout << "\n--- ZEXALL: XOR r ---" << std::endl;
    
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.B = static_cast<uint8_t>(b);
            mem.data[0x1000] = 0xA8;  // XOR B
            
            execute_opcode(&cpu);
            
            uint8_t result = static_cast<uint8_t>(a ^ b);
            ZEX_ASSERT_EQ(cpu.A, result, "XOR B résultat");
            
            // Flags XOR : S,Z,PV=parité(result),H=0,N=0,C=0
            bool exp_z = (result == 0);
            bool exp_s = (result & 0x80) != 0;
            bool exp_h = false;
            bool exp_c = false;
            bool exp_pv = z80_parity(result);
            
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_Z) != 0, exp_z, "XOR : flag Z");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_S) != 0, exp_s, "XOR : flag S");
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_H) != 0, exp_h, "XOR : H=0");
        }
    }
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_bitmanip_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Manipulation bits");
    
    suite->add(test_zex_and);
    suite->add(test_zex_or);
    suite->add(test_zex_xor);
    
    return suite;
}