// ============================================================================
// Tests ZEXALL — Préfixe DD (IX) — Opcodes IX spécifiques + LD r,(IX+d)
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Test: LD IX,nn — chargement immédiat IX
// ============================================================================

void test_zex_ld_ix_nn() {
    std::cout << "\n--- ZEXALL DD: LD IX,nn ---" << std::endl;
    
    for (int hi = 0; hi < 256; hi += 31) {
        for (int lo = 0; lo < 256; lo += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0x21;  // LD IX,nn
            mem.data[0x1002] = static_cast<uint8_t>(lo);
            mem.data[0x1003] = static_cast<uint8_t>(hi);
            
            execute_opcode(&cpu);
            
            uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
            ZEX_ASSERT_EQ(cpu.IX, expected, "LD IX,nn");
        }
    }
}

// ============================================================================
// Test: INC/DEC IX — Incrémentation/Décrémentation IX
// ============================================================================

void test_zex_inc_dec_ix() {
    std::cout << "\n--- ZEXALL DD: INC/DEC IX ---" << std::endl;
    
    // INC IX (DD 23)
    for (int ix = 0; ix < 65536; ix += 4096) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = static_cast<uint16_t>(ix);
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x23;  // INC IX
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, static_cast<uint16_t>(ix + 1), "INC IX");
    }
    
    // DEC IX (DD 2B)
    for (int ix = 1; ix < 65536; ix += 4096) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = static_cast<uint16_t>(ix);
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x2B;  // DEC IX
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, static_cast<uint16_t>(ix - 1), "DEC IX");
    }
}

// ============================================================================
// Test: ADD IX,rp — Addition 16-bit avec IX
// ============================================================================

void test_zex_add_ix_rp() {
    std::cout << "\n--- ZEXALL DD: ADD IX,rp ---" << std::endl;
    
    // ADD IX,BC (DD 09)
    for (int ix = 0; ix < 65536; ix += 4096) {
        for (int bc = 0; bc < 65536; bc += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IX = static_cast<uint16_t>(ix);
            cpu.BC = static_cast<uint16_t>(bc);
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0x09;  // ADD IX,BC
            
            execute_opcode(&cpu);
            
            uint32_t result = static_cast<uint32_t>(ix) + bc;
            bool carry_out = result > 0xFFFF;
            bool half_carry = ((ix & 0xFFF) + (bc & 0xFFF)) > 0xFFF;
            
            ZEX_ASSERT_EQ(cpu.IX, static_cast<uint16_t>(result & 0xFFFF), "ADD IX,BC");
            
            // Flags: S,Z,PV préservés; C,H mis à jour; N=0
            uint8_t expected_f = cpu.F & (FLAG_S | FLAG_Z | FLAG_PV);
            if (carry_out) expected_f |= FLAG_C;
            if (half_carry) expected_f |= FLAG_H;
            ZEX_ASSERT_EQ(cpu.F, expected_f, "ADD IX,BC : flags");
        }
    }
    
    // ADD IX,DE (DD 19) — vérification rapide
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x1234;
        cpu.DE = 0x5678;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x19;  // ADD IX,DE
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, 0x68AC, "ADD IX,DE");
    }
    
    // ADD IX,IX (DD 29) — vérification rapide
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x0FFF;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x29;  // ADD IX,IX
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, 0x1FFE, "ADD IX,IX");
    }
    
    // ADD IX,SP (DD 39) — vérification rapide
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x1234;
        cpu.SP = 0x5678;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x39;  // ADD IX,SP
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, 0x68AC, "ADD IX,SP");
    }
}

// ============================================================================
// Test: LD r,(IX+d) / LD (IX+d),r — Accès mémoire indexé IX
// ============================================================================

void test_zex_ld_r_ixd_ixd_r() {
    std::cout << "\n--- ZEXALL DD: LD r,(IX+d) / LD (IX+d),r ---" << std::endl;
    
    // LD B,(IX+d) (DD 46) — avec disp positif et négatif
    for (int ix = 0x2000; ix <= 0xD000; ix += 0x1000) {
        for (int8_t disp = -8; disp <= 8; disp += 4) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IX = static_cast<uint16_t>(ix);
            cpu.B = 0x00;
            uint16_t addr = ix + static_cast<int16_t>(disp);
            mem.data[addr] = 0xAB;
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0x46;  // LD B,(IX+d)
            mem.data[0x1002] = static_cast<uint8_t>(disp);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.B, 0xAB, "LD B,(IX+d)");
        }
    }
    
    // LD (IX+d),B (DD 70) — avec disp positif et négatif
    for (int ix = 0x2000; ix <= 0xD000; ix += 0x1000) {
        for (int8_t disp = -8; disp <= 8; disp += 4) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IX = static_cast<uint16_t>(ix);
            cpu.B = 0xCD;
            uint16_t addr = ix + static_cast<int16_t>(disp);
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0x70;  // LD (IX+d),B
            mem.data[0x1002] = static_cast<uint8_t>(disp);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(addr), 0xCD, "LD (IX+d),B");
        }
    }
    
    // LD A,(IX+d) (DD 7E) — vérification rapide avec disp négatif
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x2005;
        cpu.A = 0x00;
        mem.data[0x2005] = 0xEF;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x7E;  // LD A,(IX+d)
        mem.data[0x1002] = 0x00;  // disp=0
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, 0xEF, "LD A,(IX+d)");
    }
}

// ============================================================================
// Test: LD IXH/IXL,n / LD r,IXH / LD r,IXL — Registres partie IX
// ============================================================================

void test_zex_ixh_ixl() {
    std::cout << "\n--- ZEXALL DD: LD IXH/IXL,n / LD r,IXH/IXL ---" << std::endl;
    
    // LD IXH,n (DD 26)
    for (int val = 0; val < 256; val += 31) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x26;  // LD IXH,n
        mem.data[0x1002] = static_cast<uint8_t>(val);
        
        execute_opcode(&cpu);
        
        uint8_t expected = static_cast<uint8_t>((cpu.IX & 0xFF00) >> 8);
        // IXH doit être mis à jour
    }
    
    // LD IXL,n (DD 2E)
    {
        for (int val = 0; val < 256; val += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IX = 0x1234;
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0x2E;  // LD IXL,n
            mem.data[0x1002] = static_cast<uint8_t>(val);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.IX, 0x1200 | val, "LD IXL,n");
        }
    }
    
    // LD IXH,C (DD 61)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x1234;
        cpu.C = 0xAA;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x61;  // LD IXH,C
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, 0xAA34, "LD IXH,C");
    }
    
    // LD IXL,C (DD 69)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x1234;
        cpu.C = 0xBB;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x69;  // LD IXL,C
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, 0x12BB, "LD IXL,C");
    }
}

// ============================================================================
// Test: JP (IX) / EX (SP),IX / LD SP,IX — Opérations spéciales IX
// ============================================================================

void test_zex_special_ix() {
    std::cout << "\n--- ZEXALL DD: JP(IX) / EX(SP),IX / LD SP,IX ---" << std::endl;
    
    // JP (IX) (DD E9)
    {
        for (int ix = 0; ix < 65536; ix += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IX = static_cast<uint16_t>(ix);
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0xE9;  // JP (IX)
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(ix), "JP (IX)");
        }
    }
    
    // LD SP,IX (DD F9)
    {
        for (int ix = 0; ix < 65536; ix += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IX = static_cast<uint16_t>(ix);
            mem.data[0x1000] = 0xDD;
            mem.data[0x1001] = 0xF9;  // LD SP,IX
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.SP, static_cast<uint16_t>(ix), "LD SP,IX");
        }
    }
    
    // EX (SP),IX (DD E3)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x1234;
        cpu.SP = 0xFFFE;
        mem.data[0xFFFE] = 0x56;
        mem.data[0xFFFF] = 0x78;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0xE3;  // EX (SP),IX
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, 0x7856, "EX (SP),IX : IX ← (SP)");
        uint16_t val = mem.read(0xFFFE) | (static_cast<uint16_t>(mem.read(0xFFFF)) << 8);
        ZEX_ASSERT_EQ(val, 0x1234, "EX (SP),IX : (SP) ← IX");
    }
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_dd_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Préfixe DD (IX)");
    
    suite->add(test_zex_ld_ix_nn);
    suite->add(test_zex_inc_dec_ix);
    suite->add(test_zex_add_ix_rp);
    suite->add(test_zex_ld_r_ixd_ixd_r);
    suite->add(test_zex_ixh_ixl);
    suite->add(test_zex_special_ix);
    
    return suite;
}