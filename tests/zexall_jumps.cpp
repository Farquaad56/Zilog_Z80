// ============================================================================
// Tests ZEXALL — Instructions de saut (JP/JR/CALL/RET) et contrôle pile
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Test: JP nn — saut inconditionnel
// ============================================================================

void test_zex_jp() {
    std::cout << "\n--- ZEXALL: JP nn ---" << std::endl;
    
    // Réduit : 16 itérations au lieu de 256 pour performance
    for (int addr = 0; addr < 65536; addr += 4096) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0xC3;  // JP nn
        mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(addr), "JP nn");
    }
}

// ============================================================================
// Test: JP cc,nn — saut conditionnel
// ============================================================================

void test_zex_jp_cc() {
    std::cout << "\n--- ZEXALL: JP cc,nn ---" << std::endl;
    
    uint16_t target = 0x2000;
    
    // JP NZ,nn (C2)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = 0;  // Z=0
        mem.data[0x1000] = 0xC2;
        mem.data[0x1001] = static_cast<uint8_t>(target & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((target >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, target, "JP NZ,nn pris");
    }
    
    // JP Z,nn (CA) — avec Z=1
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = FLAG_Z;
        mem.data[0x1000] = 0xCA;
        mem.data[0x1001] = static_cast<uint8_t>(target & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((target >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, target, "JP Z,nn pris");
    }
    
    // JP NC,nn (D2) — avec C=0
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = 0;
        mem.data[0x1000] = 0xD2;
        mem.data[0x1001] = static_cast<uint8_t>(target & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((target >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, target, "JP NC,nn pris");
    }
    
    // JP C,nn (DA) — avec C=1
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = FLAG_C;
        mem.data[0x1000] = 0xDA;
        mem.data[0x1001] = static_cast<uint8_t>(target & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((target >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, target, "JP C,nn pris");
    }
}

// ============================================================================
// Test: JR d — saut relatif
// ============================================================================

void test_zex_jr() {
    std::cout << "\n--- ZEXALL: JR d ---" << std::endl;
    
    // Bug FIX : utiliser int pour le compteur (int8_t déborde à 127 → UB)
    for (int disp_val = -128; disp_val <= 127; disp_val += 13) {
        int8_t disp = static_cast<int8_t>(disp_val);
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t base_pc = 0x1000;
        cpu.PC = base_pc;
        mem.data[base_pc] = 0x18;
        mem.data[base_pc + 1] = static_cast<uint8_t>(disp);
        
        execute_opcode(&cpu);
        
        // CORRECTION : utiliser int32_t pour gérer correctement disp négatif
        int32_t expected_pc = static_cast<int32_t>(base_pc) + 2 + static_cast<int32_t>(disp);
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(expected_pc), "JR d");
    }
    
    // JR NZ,d (0x20) — PRIS quand Z=0 (NZ = Not Zero)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t base_pc = 0x1000;
        int8_t disp = -5;
        cpu.PC = base_pc;
        cpu.F = 0;  // Z=0 → NZ est VRAI → JR pris
        mem.data[base_pc] = 0x20;
        mem.data[base_pc + 1] = static_cast<uint8_t>(disp);
        
        execute_opcode(&cpu);
        
        uint32_t expected = static_cast<uint32_t>(base_pc) + 2 + static_cast<int32_t>(disp);
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(expected), "JR NZ,d pris");
    }
    
    // JR NZ,d (0x20) — NON PRIS quand Z=1
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t base_pc = 0x1000;
        int8_t disp = -5;
        cpu.PC = base_pc;
        cpu.F = FLAG_Z;  // Z=1 → NZ est FAUX → JR non pris
        mem.data[base_pc] = 0x20;
        mem.data[base_pc + 1] = static_cast<uint8_t>(disp);
        
        execute_opcode(&cpu);
        
        // Bug FIX : z80_fetch_byte incrémente PC à chaque appel.
        // Après fetch opcode (PC=base+1) ET fetch disp (PC=base+2),
        // même si condition non prise, PC est déjà à base_pc + 2.
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(base_pc + 2), "JR NZ,d non pris");
    }
    
    // JR Z,d (0x28) — pris quand Z=1
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t base_pc = 0x1000;
        int8_t disp = 10;
        cpu.PC = base_pc;
        cpu.F = FLAG_Z;
        mem.data[base_pc] = 0x28;
        mem.data[base_pc + 1] = static_cast<uint8_t>(disp);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(base_pc + 2 + disp), "JR Z,d pris");
    }
}

// ============================================================================
// Test: CALL nn / CALL cc,nn
// ============================================================================

void test_zex_call() {
    std::cout << "\n--- ZEXALL: CALL nn ---" << std::endl;
    
    // 16 itérations pour performance
    for (int addr = 0; addr < 65536; addr += 4096) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFF;
        mem.data[0x1000] = 0xCD;  // CALL nn
        mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(addr), "CALL nn");
        
        // Vérifier que PC+3 a été poussé sur la pile
        uint16_t ret_addr = mem.read(cpu.SP) | (static_cast<uint16_t>(mem.read(cpu.SP + 1)) << 8);
        ZEX_ASSERT_EQ(ret_addr, 0x1003, "CALL : retour en mémoire");
    }
}

// ============================================================================
// Test: RET / RET cc
// ============================================================================

void test_zex_ret() {
    std::cout << "\n--- ZEXALL: RET ---" << std::endl;
    
    // RET inconditionnel (0xC9)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t ret_addr = 0x2000;
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        mem.data[cpu.SP] = static_cast<uint8_t>(ret_addr & 0xFF);
        mem.data[cpu.SP + 1] = static_cast<uint8_t>((ret_addr >> 8) & 0xFF);
        mem.data[0x1000] = 0xC9;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, ret_addr, "RET");
    }
    
    // RET NZ (0xC0) — pris quand Z=0
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t ret_addr = 0x3000;
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        mem.data[cpu.SP] = static_cast<uint8_t>(ret_addr & 0xFF);
        mem.data[cpu.SP + 1] = static_cast<uint8_t>((ret_addr >> 8) & 0xFF);
        cpu.F = 0;  // Z=0
        mem.data[0x1000] = 0xC0;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, ret_addr, "RET NZ pris");
    }
    
    // RET Z (0xC8) — pris quand Z=1
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t ret_addr = 0x4000;
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        mem.data[cpu.SP] = static_cast<uint8_t>(ret_addr & 0xFF);
        mem.data[cpu.SP + 1] = static_cast<uint8_t>((ret_addr >> 8) & 0xFF);
        cpu.F = FLAG_Z;
        mem.data[0x1000] = 0xC8;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, ret_addr, "RET Z pris");
    }
}

// ============================================================================
// Test: PUSH rr / POP rr
// ============================================================================

void test_zex_push_pop() {
    std::cout << "\n--- ZEXALL: PUSH/POP ---" << std::endl;
    
    // PUSH BC (0xC5) — réduit à 16 valeurs pour performance
    {
        for (int bc = 0; bc < 65536; bc += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.SP = 0xFFFE;
            cpu.BC = static_cast<uint16_t>(bc);
            mem.data[0x1000] = 0xC5;  // PUSH BC
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.SP, 0xFFFC, "PUSH BC : SP-2");
            
            uint16_t val = mem.read(cpu.SP) | (static_cast<uint16_t>(mem.read(cpu.SP + 1)) << 8);
            ZEX_ASSERT_EQ(val, static_cast<uint16_t>(bc), "PUSH BC : valeur sauvegardée");
        }
    }
    
    // PUSH AF (0xF5) — réduit à 16 valeurs
    {
        for (int af = 0; af < 65536; af += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.SP = 0xFFFE;
            cpu.AF = static_cast<uint16_t>(af);
            mem.data[0x1000] = 0xF5;  // PUSH AF
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.SP, 0xFFFC, "PUSH AF : SP-2");
        }
    }
    
    // POP BC (0xC1)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t val = 0x789A;
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        mem.data[cpu.SP] = static_cast<uint8_t>(val & 0xFF);
        mem.data[cpu.SP + 1] = static_cast<uint8_t>((val >> 8) & 0xFF);
        mem.data[0x1000] = 0xC1;  // POP BC
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.BC, val, "POP BC");
        // Bug FIX : SP doit être SP+2 après POP (0xFFFE + 2 = 0x1000)
        ZEX_ASSERT_EQ(cpu.SP, static_cast<uint16_t>(0xFFFE + 2), "POP BC : SP+2");
    }
}

// ============================================================================
// Test: RST — appel sur vecteur
// ============================================================================

void test_zex_RST() {
    std::cout << "\n--- ZEXALL: RST ---" << std::endl;
    
    uint16_t addresses[] = {0x00, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38};
    uint8_t opcodes[] = {0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xEF, 0xF7, 0xFF};
    
    for (int i = 0; i < 8; i++) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        uint16_t ret_addr = 0x5000;
        mem.data[cpu.SP] = static_cast<uint8_t>(ret_addr & 0xFF);
        mem.data[cpu.SP + 1] = static_cast<uint8_t>((ret_addr >> 8) & 0xFF);
        mem.data[0x1000] = opcodes[i];
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, addresses[i], "RST");
    }
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_jump_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Sauts");
    
    suite->add(test_zex_jp);
    suite->add(test_zex_jp_cc);
    suite->add(test_zex_jr);
    suite->add(test_zex_call);
    suite->add(test_zex_ret);
    
    return suite;
}

ZexTestSuite* create_zexall_callret_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — CALL/RET complets");
    
    suite->add(test_zex_call);
    suite->add(test_zex_ret);
    suite->add(test_zex_RST);
    
    return suite;
}

ZexTestSuite* create_zexall_ppcontrol_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Contrôle pile");
    
    suite->add(test_zex_push_pop);
    
    return suite;
}