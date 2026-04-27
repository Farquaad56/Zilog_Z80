// ============================================================================
// Tests ZEXALL — Fondamentaux (NOP, flags, registres)
// ============================================================================

#include "zexall_tests.h"

// Variables globales
int zex_tests_passed = 0;
int zex_tests_failed = 0;

// ============================================================================
// Test: NOP (0x00)
// ============================================================================

void test_zex_nop() {
    std::cout << "\n--- ZEXALL: NOP (0x00) ---" << std::endl;
    
    // Tester NOP avec différents états de flags
    for (int f = 0; f < 256; f += 17) {  // Échantillonner les flags
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = static_cast<uint8_t>(f);
        cpu.A = 0xAA;
        cpu.B = 0x55;
        mem.data[0x1000] = 0x00;
        
        int cycles = execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cycles, 4, "NOP = 4 T-states");
        ZEX_ASSERT_EQ(cpu.PC, 0x1001, "PC incrémente de 1");
        ZEX_ASSERT_EQ(cpu.A, 0xAA, "A inchangé après NOP");
        ZEX_ASSERT_EQ(cpu.B, 0x55, "B inchangé après NOP");
        ZEX_ASSERT_EQ(cpu.F, static_cast<uint8_t>(f), "Flags inchangés après NOP");
    }
}

// ============================================================================
// Test: HALT (0x76)
// ============================================================================

void test_zex_halt() {
    std::cout << "\n--- ZEXALL: HALT (0x76) ---" << std::endl;
    
    Z80 cpu;
    TestMemory mem;
    init_test_cpu(&cpu, &mem);
    
    cpu.PC = 0x1000;
    mem.data[0x1000] = 0x76;
    
    int cycles = execute_opcode(&cpu);
    
    ZEX_ASSERT_EQ(cycles, 4, "HALT = 4 T-states");
    ZEX_ASSERT_TRUE(cpu.halted, "CPU en état HALT");
}

// ============================================================================
// Test: Flags — DI (0xF3), EI (0xFB)
// ============================================================================

void test_zex_di_ei() {
    std::cout << "\n--- ZEXALL: DI/EI ---" << std::endl;
    
    // Test DI
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = true;
        mem.data[0x1000] = 0xF3;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_FALSE(cpu.IFF1, "DI : IFF1 = false");
    }
    
    // Test EI
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = false;
        mem.data[0x1000] = 0xFB;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_TRUE(cpu.IFF1, "EI : IFF1 = true");
    }
}

// ============================================================================
// Test: CPL (0x2F), SCF (0x37), CCF (0x3F)
// ============================================================================

void test_zex_cpl() {
    std::cout << "\n--- ZEXALL: CPL (0x2F) ---" << std::endl;
    
    for (int a = 0; a < 256; a += 13) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = static_cast<uint8_t>(a);
        mem.data[0x1000] = 0x2F;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(~a), "A inversé après CPL");
        ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_H), "CPL : H = 1");
        ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_N), "CPL : N = 1");
    }
}

void test_zex_scf() {
    std::cout << "\n--- ZEXALL: SCF (0x37) ---" << std::endl;
    
    Z80 cpu;
    TestMemory mem;
    init_test_cpu(&cpu, &mem);
    
    cpu.PC = 0x1000;
    cpu.F = 0xFF;  // Tous flags à 1
    mem.data[0x1000] = 0x37;
    
    execute_opcode(&cpu);
    
    ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_C), "SCF : C = 1");
    ZEX_ASSERT_FALSE(TEST_FLAG(&cpu, FLAG_N), "SCF : N = 0");
    ZEX_ASSERT_FALSE(TEST_FLAG(&cpu, FLAG_H), "SCF : H = 0");
}

void test_zex_ccf() {
    std::cout << "\n--- ZEXALL: CCF (0x3F) ---" << std::endl;
    
    // Test avec C = 0
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = 0x00;
        mem.data[0x1000] = 0x3F;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_C), "CCF C=0 → C=1");
    }
    
    // Test avec C = 1
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = FLAG_C;
        mem.data[0x1000] = 0x3F;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_FALSE(TEST_FLAG(&cpu, FLAG_C), "CCF C=1 → C=0");
    }
}

// ============================================================================
// Test: EX AF,AF' (0x08)
// ============================================================================

void test_zex_ex_af_af() {
    std::cout << "\n--- ZEXALL: EX AF,AF' (0x08) ---" << std::endl;
    
    Z80 cpu;
    TestMemory mem;
    init_test_cpu(&cpu, &mem);
    
    cpu.PC = 0x1000;
    cpu.AF = 0x1234;
    cpu.AF_ = 0x5678;
    mem.data[0x1000] = 0x08;
    
    execute_opcode(&cpu);
    
    ZEX_ASSERT_EQ(cpu.AF, 0x5678, "AF ↔ AF'");
    ZEX_ASSERT_EQ(cpu.AF_, 0x1234, "AF' ↔ AF");
}

// ============================================================================
// Test: EXX (0xD9)
// ============================================================================

void test_zex_exx() {
    std::cout << "\n--- ZEXALL: EXX (0xD9) ---" << std::endl;
    
    Z80 cpu;
    TestMemory mem;
    init_test_cpu(&cpu, &mem);
    
    cpu.PC = 0x1000;
    cpu.BC = 0x1234;
    cpu.DE = 0x5678;
    cpu.HL = 0x9ABC;
    cpu.BC_ = 0xDEF0;
    cpu.DE_ = 0x1234;
    cpu.HL_ = 0x5678;
    mem.data[0x1000] = 0xD9;
    
    execute_opcode(&cpu);
    
    ZEX_ASSERT_EQ(cpu.BC, 0xDEF0, "BC ↔ BC'");
    ZEX_ASSERT_EQ(cpu.DE, 0x1234, "DE ↔ DE'");
    ZEX_ASSERT_EQ(cpu.HL, 0x5678, "HL ↔ HL'");
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_basic_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Fondamentaux");
    
    suite->add(test_zex_nop);
    suite->add(test_zex_halt);
    suite->add(test_zex_di_ei);
    suite->add(test_zex_cpl);
    suite->add(test_zex_scf);
    suite->add(test_zex_ccf);
    suite->add(test_zex_ex_af_af);
    suite->add(test_zex_exx);
    
    return suite;
}