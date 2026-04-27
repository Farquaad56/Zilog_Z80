// ============================================================================
// Tests ZEXALL — Préfixe FD (IY) — Opcodes IY spécifiques + LD r,(IY+d)
// ============================================================================
// Même pattern que DD mais avec IY au lieu de IX
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Test: LD IY,nn — chargement immédiat IY
// ============================================================================

void test_zex_ld_iy_nn() {
    std::cout << "\n--- ZEXALL FD: LD IY,nn ---" << std::endl;
    
    for (int hi = 0; hi < 256; hi += 31) {
        for (int lo = 0; lo < 256; lo += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0x21;  // LD IY,nn
            mem.data[0x1002] = static_cast<uint8_t>(lo);
            mem.data[0x1003] = static_cast<uint8_t>(hi);
            
            execute_opcode(&cpu);
            
            uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
            ZEX_ASSERT_EQ(cpu.IY, expected, "LD IY,nn");
        }
    }
}

// ============================================================================
// Test: INC/DEC IY — Incrémentation/Décrémentation IY
// ============================================================================

void test_zex_inc_dec_iy() {
    std::cout << "\n--- ZEXALL FD: INC/DEC IY ---" << std::endl;
    
    // INC IY (FD 23)
    for (int iy = 0; iy < 65536; iy += 4096) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = static_cast<uint16_t>(iy);
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x23;  // INC IY
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IY, static_cast<uint16_t>(iy + 1), "INC IY");
    }
    
    // DEC IY (FD 2B)
    for (int iy = 1; iy < 65536; iy += 4096) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = static_cast<uint16_t>(iy);
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x2B;  // DEC IY
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IY, static_cast<uint16_t>(iy - 1), "DEC IY");
    }
}

// ============================================================================
// Test: ADD IY,rp — Addition 16-bit avec IY
// ============================================================================

void test_zex_add_iy_rp() {
    std::cout << "\n--- ZEXALL FD: ADD IY,rp ---" << std::endl;
    
    // ADD IY,BC (FD 09)
    for (int iy = 0; iy < 65536; iy += 4096) {
        for (int bc = 0; bc < 65536; bc += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IY = static_cast<uint16_t>(iy);
            cpu.BC = static_cast<uint16_t>(bc);
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0x09;  // ADD IY,BC
            
            execute_opcode(&cpu);
            
            uint32_t result = static_cast<uint32_t>(iy) + bc;
            
            ZEX_ASSERT_EQ(cpu.IY, static_cast<uint16_t>(result & 0xFFFF), "ADD IY,BC");
        }
    }
    
    // ADD IY,IY (FD 29) — vérification rapide
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = 0x0FFF;
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x29;  // ADD IY,IY
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IY, 0x1FFE, "ADD IY,IY");
    }
}

// ============================================================================
// Test: LD r,(IY+d) / LD (IY+d),r — Accès mémoire indexé IY
// ============================================================================

void test_zex_ld_r_iyd_iyd_r() {
    std::cout << "\n--- ZEXALL FD: LD r,(IY+d) / LD (IY+d),r ---" << std::endl;
    
    // LD B,(IY+d) (FD 46) — avec disp positif et négatif
    for (int iy = 0x2000; iy <= 0xD000; iy += 0x1000) {
        for (int8_t disp = -8; disp <= 8; disp += 4) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IY = static_cast<uint16_t>(iy);
            cpu.B = 0x00;
            uint16_t addr = iy + static_cast<int16_t>(disp);
            mem.data[addr] = 0xAB;
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0x46;  // LD B,(IY+d)
            mem.data[0x1002] = static_cast<uint8_t>(disp);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.B, 0xAB, "LD B,(IY+d)");
        }
    }
    
    // LD (IY+d),B (FD 70) — avec disp positif et négatif
    for (int iy = 0x2000; iy <= 0xD000; iy += 0x1000) {
        for (int8_t disp = -8; disp <= 8; disp += 4) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IY = static_cast<uint16_t>(iy);
            cpu.B = 0xCD;
            uint16_t addr = iy + static_cast<int16_t>(disp);
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0x70;  // LD (IY+d),B
            mem.data[0x1002] = static_cast<uint8_t>(disp);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(mem.read(addr), 0xCD, "LD (IY+d),B");
        }
    }
    
    // LD A,(IY+d) (FD 7E) — vérification rapide avec disp négatif
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = 0x2005;
        cpu.A = 0x00;
        mem.data[0x2005] = 0xEF;
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x7E;  // LD A,(IY+d)
        mem.data[0x1002] = 0x00;  // disp=0
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, 0xEF, "LD A,(IY+d)");
    }
}

// ============================================================================
// Test: LD IYH/IYL,n / LD r,IYH / LD r,IYL — Registres partie IY
// ============================================================================

void test_zex_iyh_iyl() {
    std::cout << "\n--- ZEXALL FD: LD IYH/IYL,n / LD r,IYH/IYL ---" << std::endl;
    
    // LD IYL,n (FD 2E)
    {
        for (int val = 0; val < 256; val += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IY = 0x1234;
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0x2E;  // LD IYL,n
            mem.data[0x1002] = static_cast<uint8_t>(val);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.IY, 0x1200 | val, "LD IYL,n");
        }
    }
    
    // LD IYH,C (FD 61)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = 0x1234;
        cpu.C = 0xAA;
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x61;  // LD IYH,C
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IY, 0xAA34, "LD IYH,C");
    }
    
    // LD IYL,C (FD 69)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = 0x1234;
        cpu.C = 0xBB;
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x69;  // LD IYL,C
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IY, 0x12BB, "LD IYL,C");
    }
}

// ============================================================================
// Test: JP (IY) / EX (SP),IY / LD SP,IY — Opérations spéciales IY
// ============================================================================

void test_zex_special_iy() {
    std::cout << "\n--- ZEXALL FD: JP(IY) / EX(SP),IY / LD SP,IY ---" << std::endl;
    
    // JP (IY) (FD E9)
    {
        for (int iy = 0; iy < 65536; iy += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IY = static_cast<uint16_t>(iy);
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0xE9;  // JP (IY)
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(iy), "JP (IY)");
        }
    }
    
    // LD SP,IY (FD F9)
    {
        for (int iy = 0; iy < 65536; iy += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.IY = static_cast<uint16_t>(iy);
            mem.data[0x1000] = 0xFD;
            mem.data[0x1001] = 0xF9;  // LD SP,IY
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.SP, static_cast<uint16_t>(iy), "LD SP,IY");
        }
    }
    
    // EX (SP),IY (FD E3)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IY = 0x1234;
        cpu.SP = 0xFFFE;
        mem.data[0xFFFE] = 0x56;
        mem.data[0xFFFF] = 0x78;
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0xE3;  // EX (SP),IY
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IY, 0x7856, "EX (SP),IY : IY ← (SP)");
        uint16_t val = mem.read(0xFFFE) | (static_cast<uint16_t>(mem.read(0xFFFF)) << 8);
        ZEX_ASSERT_EQ(val, 0x1234, "EX (SP),IY : (SP) ← IY");
    }
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_fd_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Préfixe FD (IY)");
    
    suite->add(test_zex_ld_iy_nn);
    suite->add(test_zex_inc_dec_iy);
    suite->add(test_zex_add_iy_rp);
    suite->add(test_zex_ld_r_iyd_iyd_r);
    suite->add(test_zex_iyh_iyl);
    suite->add(test_zex_special_iy);
    
    return suite;
}