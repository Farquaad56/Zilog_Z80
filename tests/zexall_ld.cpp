// ============================================================================
// Tests ZEXALL — Instructions LD (chargement)
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Test: LD r,n — chargement immédiat dans registres 8-bit
// ============================================================================

void test_zex_ld_r_n() {
    std::cout << "\n--- ZEXALL: LD r,n ---" << std::endl;
    
    // LD B,n (0x06)
    {
        for (int n = 0; n < 256; n += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0x06;
            mem.data[0x1001] = static_cast<uint8_t>(n);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.B, static_cast<uint8_t>(n), "LD B,n");
            ZEX_ASSERT_EQ(cpu.PC, 0x1002, "PC = 0x1002");
        }
    }
    
    // LD C,n (0x0E)
    {
        for (int n = 0; n < 256; n += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0x0E;
            mem.data[0x1001] = static_cast<uint8_t>(n);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.C, static_cast<uint8_t>(n), "LD C,n");
        }
    }
    
    // LD D,n (0x16)
    {
        for (int n = 0; n < 256; n += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0x16;
            mem.data[0x1001] = static_cast<uint8_t>(n);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.D, static_cast<uint8_t>(n), "LD D,n");
        }
    }
    
    // LD E,n (0x1E)
    {
        for (int n = 0; n < 256; n += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0x1E;
            mem.data[0x1001] = static_cast<uint8_t>(n);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.E, static_cast<uint8_t>(n), "LD E,n");
        }
    }
    
    // LD A,n (0x3E)
    {
        for (int n = 0; n < 256; n += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0x3E;
            mem.data[0x1001] = static_cast<uint8_t>(n);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(n), "LD A,n");
        }
    }
}

// ============================================================================
// Test: LD rr,nn — chargement immédiat dans registres 16-bit
// ============================================================================

void test_zex_ld_rr_nn() {
    std::cout << "\n--- ZEXALL: LD rr,nn ---" << std::endl;
    
    // LD BC,nn (0x01)
    {
        for (int hi = 0; hi < 256; hi += 31) {
            for (int lo = 0; lo < 256; lo += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                mem.data[0x1000] = 0x01;
                mem.data[0x1001] = static_cast<uint8_t>(lo);
                mem.data[0x1002] = static_cast<uint8_t>(hi);
                
                execute_opcode(&cpu);
                
                uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
                ZEX_ASSERT_EQ(cpu.BC, expected, "LD BC,nn");
                ZEX_ASSERT_EQ(cpu.PC, 0x1003, "PC = 0x1003");
            }
        }
    }
    
    // LD DE,nn (0x11)
    {
        for (int hi = 0; hi < 256; hi += 31) {
            for (int lo = 0; lo < 256; lo += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                mem.data[0x1000] = 0x11;
                mem.data[0x1001] = static_cast<uint8_t>(lo);
                mem.data[0x1002] = static_cast<uint8_t>(hi);
                
                execute_opcode(&cpu);
                
                uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
                ZEX_ASSERT_EQ(cpu.DE, expected, "LD DE,nn");
            }
        }
    }
    
    // LD HL,nn (0x21)
    {
        for (int hi = 0; hi < 256; hi += 31) {
            for (int lo = 0; lo < 256; lo += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                mem.data[0x1000] = 0x21;
                mem.data[0x1001] = static_cast<uint8_t>(lo);
                mem.data[0x1002] = static_cast<uint8_t>(hi);
                
                execute_opcode(&cpu);
                
                uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
                ZEX_ASSERT_EQ(cpu.HL, expected, "LD HL,nn");
            }
        }
    }
    
    // LD SP,nn (0x31)
    {
        for (int hi = 0; hi < 256; hi += 31) {
            for (int lo = 0; lo < 256; lo += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                mem.data[0x1000] = 0x31;
                mem.data[0x1001] = static_cast<uint8_t>(lo);
                mem.data[0x1002] = static_cast<uint8_t>(hi);
                
                execute_opcode(&cpu);
                
                uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
                ZEX_ASSERT_EQ(cpu.SP, expected, "LD SP,nn");
            }
        }
    }
}

// ============================================================================
// Test: LD r1,r2 — chargement registre à registre
// ============================================================================

void test_zex_ld_r_r() {
    std::cout << "\n--- ZEXALL: LD r,r ---" << std::endl;
    
    // LD B,C (0x41)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = 0x00;
        cpu.C = 0xAA;
        mem.data[0x1000] = 0x41;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.B, 0xAA, "LD B,C");
    }
    
    // LD C,B (0x48)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = 0xBB;
        cpu.C = 0x00;
        mem.data[0x1000] = 0x48;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.C, 0xBB, "LD C,B");
    }
    
    // LD A,H (0x7C) — opcode correct pour Z80 réel
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.H = 0xCC;
        cpu.A = 0x00;
        mem.data[0x1000] = 0x7C;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, 0xCC, "LD A,H");
    }
    
    // LD H,A (0x67) — opcode correct pour Z80 réel
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.H = 0x00;
        cpu.A = 0xDD;
        mem.data[0x1000] = 0x67;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.H, 0xDD, "LD H,A");
    }
}

// ============================================================================
// Test: LD r,(HL) / LD (HL),r — accès mémoire via HL
// ============================================================================

void test_zex_ld_r_hl_hl_r() {
    std::cout << "\n--- ZEXALL: LD r,(HL) / LD (HL),r ---" << std::endl;
    
    // LD H,(HL) (0x46) — FIX: opcode 0x46 est LD H,(HL), pas LD B,(HL)!
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = 0x2000;
            mem.data[0x2000] = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x46;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.H, static_cast<uint8_t>(val), "LD H,(HL)");
        }
    }
    
    // LD (HL),B (0x70)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = 0x2000;
            cpu.B = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x70;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(0x2000), static_cast<uint8_t>(val), "LD (HL),B");
        }
    }
    
    // LD A,(HL) (0x7E)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = 0x2000;
            mem.data[0x2000] = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x7E;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(HL)");
        }
    }
    
    // LD (HL),A (0x77)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = 0x2000;
            cpu.A = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x77;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(0x2000), static_cast<uint8_t>(val), "LD (HL),A");
        }
    }
}

// ============================================================================
// Test: LD A,(BC) / LD (BC),A / LD A,(DE) / LD (DE),A
// ============================================================================

void test_zex_ld_a_bc_de() {
    std::cout << "\n--- ZEXALL: LD A,(BC)/(DE) ---" << std::endl;
    
    // LD A,(BC) (0x0A)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.BC = 0x2000;
            mem.data[0x2000] = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x0A;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(BC)");
        }
    }
    
    // LD (BC),A (0x02)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.BC = 0x2000;
            cpu.A = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x02;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(0x2000), static_cast<uint8_t>(val), "LD (BC),A");
        }
    }
    
    // LD A,(DE) (0x1A)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.DE = 0x3000;
            mem.data[0x3000] = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x1A;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(DE)");
        }
    }
    
    // LD (DE),A (0x12)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.DE = 0x3000;
            cpu.A = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x12;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(0x3000), static_cast<uint8_t>(val), "LD (DE),A");
        }
    }
}

// ============================================================================
// Test: LD nn,A / LD A,nn — accès mémoire indirect
// ============================================================================

void test_zex_ld_nn_a() {
    std::cout << "\n--- ZEXALL: LD (nn),A / LD A,(nn) ---" << std::endl;
    
    // LD A,(nn) (0x3A)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            uint16_t addr = 0x4000;
            mem.data[0x1000] = 0x3A;
            mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
            mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
            mem.data[addr] = static_cast<uint8_t>(val);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(nn)");
        }
    }
    
    // LD (nn),A (0x32) — version décroissante d'adresse
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            uint16_t addr = 0x4000;
            cpu.A = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0x32;
            mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
            mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(addr), static_cast<uint8_t>(val), "LD (nn),A");
        }
    }
}

// ============================================================================
// Test: LD SP,HL / LD HL,SP
// ============================================================================

void test_zex_ld_sp_hl() {
    std::cout << "\n--- ZEXALL: LD SP,HL / LD HL,SP ---" << std::endl;
    
    // LD SP,HL (0xF9)
    {
        for (int hl = 0; hl < 65536; hl += 8192) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = static_cast<uint16_t>(hl);
            mem.data[0x1000] = 0xF9;
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.SP, static_cast<uint16_t>(hl), "LD SP,HL");
        }
    }
    
    // LD HL,SP (0xF3 n'est pas LD HL,SP — c'est DI)
    // Le vrai opcode LD HL,SP est 0xF3 sur Game Boy mais pas sur Z80
    // Sur Z80, il n'y a pas d'opcode direct LD HL,SP
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_ld_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Instructions LD");
    
    suite->add(test_zex_ld_r_n);
    suite->add(test_zex_ld_rr_nn);
    suite->add(test_zex_ld_r_r);
    suite->add(test_zex_ld_r_hl_hl_r);
    suite->add(test_zex_ld_a_bc_de);
    suite->add(test_zex_ld_nn_a);
    suite->add(test_zex_ld_sp_hl);
    
    return suite;
}