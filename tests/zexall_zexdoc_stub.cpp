// ============================================================================
// Tests ZEXALL — ZEXDOC (Instructions documentées par Zilog)
// ============================================================================
// ZEXDOC teste uniquement les instructions documentées par Zilog
// (~200 opcodes sur les ~350 totaux du Z80)
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Helper: vérifier parité
// ============================================================================

static inline bool parity_byte(uint8_t val) {
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if (val & (1 << i)) count++;
    }
    return (count % 2) == 0;
}

// ============================================================================
// ZEXDOC: NOP, HALT, DAA, CPL, CCF, SCF, DI, EI, NEG
// ============================================================================

void test_zexdoc_misc() {
    std::cout << "\n--- ZEXDOC: NOP/HALT/DAA/CPL/CCF/SCF/DI/EI ---" << std::endl;
    
    // NOP (0x00) — 4 T-states, ne modifie rien
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = 0xAA;
        cpu.B = 0x55;
        cpu.F = 0xFF;
        mem.data[0x1000] = 0x00;
        
        int cycles = execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cycles, 4, "NOP = 4 T-states");
        ZEX_ASSERT_EQ(cpu.A, 0xAA, "NOP : A inchangé");
        ZEX_ASSERT_EQ(cpu.B, 0x55, "NOP : B inchangé");
    }
    
    // HALT (0x76) — 4 T-states
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0x76;
        
        int cycles = execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cycles, 4, "HALT = 4 T-states");
        ZEX_ASSERT_TRUE(cpu.halted, "CPU en état HALT");
    }
    
    // DAA (0x27) — Correction BCD après ADD A,r
    // Si A=0x19 avec H=1: nibble bas = 9, H=1 → +0x06 → 0x1F
    // nibble haut = 1 ≤ 9 et C=0 → pas de correction supérieure
    // Résultat réel Z80: A=0x1F (31 décimal) — PAS 0x25!
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = 0x19;
        cpu.F = FLAG_H;  // H=1 (half-carry depuis ADD précédent)
        mem.data[0x1000] = 0x27;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, 0x1F, "DAA après ADD avec H=1 : 19h → 1Fh (résultat Z80 réel)");
    }
    
    // CPL (0x2F) — Inverser A
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = 0xAA;
        mem.data[0x1000] = 0x2F;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(~0xAA), "CPL : A inversé");
    }
    
    // CCF (0x3F) — Complement Carry Flag
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = FLAG_C;  // C=1
        mem.data[0x1000] = 0x3F;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_FALSE(TEST_FLAG(&cpu, FLAG_C), "CCF : C=1→C=0");
    }
    
    // SCF (0x37) — Set Carry Flag
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = 0;  // C=0
        mem.data[0x1000] = 0x37;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_C), "SCF : C=0→C=1");
    }
    
    // DI (0xF3) — Disable Interrupts
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = true;
        mem.data[0x1000] = 0xF3;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_FALSE(cpu.IFF1, "DI : IFF1=0");
    }
    
    // EI (0xFB) — Enable Interrupts
    // Sur le vrai Z80, EI met IFF1=1 mais avec délai d'une instruction.
    // Exécuter EI puis NOP pour que IFF1 soit effectif.
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = false;
        cpu.IFF2 = true;
        mem.data[0x1000] = 0xFB;  // EI
        mem.data[0x1001] = 0x00;  // NOP
        
        execute_opcode(&cpu);  // Exécute EI → ei_delay=true, IFF2=true
        execute_opcode(&cpu);  // Exécute NOP → ei_delay=false, IFF1=IFF2=true
        
        ZEX_ASSERT_TRUE(cpu.IFF1, "EI : IFF1=1 après instruction suivante");
    }
}

// ============================================================================
// ZEXDOC: Instructions LD (documentées)
// ============================================================================

void test_zexdoc_ld() {
    std::cout << "\n--- ZEXDOC: Instructions LD ---" << std::endl;
    
    // LD r,n (06, 0E, 16, 1E, 26, 2E, 3E)
    {
        uint8_t n = 0x55;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = 0xAA;
        mem.data[0x1000] = 0x06;
        mem.data[0x1001] = n;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.B, static_cast<uint8_t>(n), "LD B,n");
    }
    
    // LD rr,nn (01, 11, 21, 31)
    {
        uint8_t lo = 0x34;
        uint8_t hi = 0x12;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = 0xFFFF;
        mem.data[0x1000] = 0x01;
        mem.data[0x1001] = lo;
        mem.data[0x1002] = hi;
        
        execute_opcode(&cpu);
        
        uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
        ZEX_ASSERT_EQ(cpu.BC, expected, "LD BC,nn");
    }
    
    // LD r,r (40-7F sauf 46,4E,56,5E,66,6E,76,7E)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = 0xAA;
        cpu.C = 0xBB;
        mem.data[0x1000] = 0x79;  // LD A,C
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(0xBB), "LD A,C");
    }
    
    // LD r,(HL) et LD (HL),r
    {
        uint8_t val = 0xAB;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.HL = 0x2000;
        // Écrire val à l'adresse 0x2000 dans la mémoire AVANT d'exécuter LD H,(HL)
        mem.data[0x2000] = val;
        mem.data[0x1000] = 0x46;  // LD H,(HL) — opcode 0x46, pas 0x66!
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.H, static_cast<uint8_t>(val), "LD H,(HL)");
    }
    
    {
        uint8_t val = 0xCD;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.HL = 0x2000;
        cpu.B = val;
        mem.data[0x1000] = 0x70;  // LD (HL),B
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(mem.read(0x2000), static_cast<uint8_t>(val), "LD (HL),B");
    }
    
    // LD A,(BC) et LD (BC),A
    {
        uint8_t val = 0xEF;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = 0x2000;
        mem.data[0x2000] = val;
        mem.data[0x1000] = 0x0A;  // LD A,(BC)
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(BC)");
    }
    
    {
        uint8_t val = 0xFE;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = 0x2000;
        cpu.A = val;
        mem.data[0x1000] = 0x02;  // LD (BC),A
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(mem.read(0x2000), static_cast<uint8_t>(val), "LD (BC),A");
    }
    
    // LD A,(DE) et LD (DE),A
    {
        uint8_t val = 0xDC;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.DE = 0x3000;
        mem.data[0x3000] = val;
        mem.data[0x1000] = 0x1A;  // LD A,(DE)
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(DE)");
    }
    
    // LD A,(nn) et LD (nn),A
    {
        uint16_t addr = 0x4000;
        uint8_t val = 0xBA;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0x3A;  // LD A,(nn)
        mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
        mem.data[addr] = val;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(val), "LD A,(nn)");
    }
    
    // LD SP,HL (0xF9) — SP = HL
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.HL = 0xFFFE;
        cpu.SP = 0x1234;
        mem.data[0x1000] = 0xF9;  // LD SP,HL
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.SP, static_cast<uint16_t>(0xFFFE), "LD SP,HL : SP=HL");
    }
}

// ============================================================================
// ZEXDOC: Arithmétique documentée (ADD, ADC, SUB, SBC, CP)
// ============================================================================

void test_zexdoc_arith() {
    std::cout << "\n--- ZEXDOC: Arithmétique ---" << std::endl;
    
    // ADD A,r — opcode 0x80+idx. ADD A,B = 0x80 (pas 0x00 qui est NOP!)
    {
        uint8_t a = 0x50;
        uint8_t b = 0x30;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.B = b;
        mem.data[0x1000] = 0x80;  // ADD A,B
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(a + b);
        ZEX_ASSERT_EQ(cpu.A, result, "ADD A,B");
    }
    
    // ADC A,C — opcode 0x89 (ADC A,C), pas 0x88 qui est ADC A,B!
    // Carry DOIT être écrit dans cpu->F, pas juste sauvegardé en variable C++
    {
        uint8_t a = 0x30;
        uint8_t c = 0x31;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.C = c;
        cpu.F = FLAG_C;  // ← Carry écrit dans les flags, pas variable locale!
        mem.data[0x1000] = 0x89;  // ADC A,C (opcode 0x89)
        
        execute_opcode(&cpu);
        
        uint16_t result = static_cast<uint16_t>(a) + c + 1;  // +1 pour carry
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "ADC A,C");
    }
    
    // SUB A,D — opcode 0x92 (SUB D), pas 0x90 qui est SUB B!
    {
        uint8_t a = 0x50;
        uint8_t d = 0x30;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.D = d;
        mem.data[0x1000] = 0x92;  // SUB A,D (opcode 0x92 = SUB D)
        
        execute_opcode(&cpu);
        
        int8_t result = static_cast<int8_t>(a) - static_cast<int8_t>(d);
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "SUB A,D");
    }
    
    // SBC A,E — opcode 0x9B (SBC A,E), pas 0x9A qui est SBC A,D!
    // Carry DOIT être écrit dans cpu->F
    {
        uint8_t a = 0x50;
        uint8_t e = 0x10;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.E = e;
        cpu.F = FLAG_C;  // ← Carry écrit dans les flags!
        mem.data[0x1000] = 0x9B;  // SBC A,E (opcode 0x9B)
        
        execute_opcode(&cpu);
        
        int16_t result = static_cast<int16_t>(a) - static_cast<int16_t>(e) - 1;  // -1 pour carry
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "SBC A,E");
    }
    
    // CP r — opcode 0xB8+idx. CP B = 0xB8 (pas 0xD8!)
    {
        uint8_t a = 0x50;
        uint8_t reg_val = 0x30;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.B = reg_val;
        mem.data[0x1000] = 0xB8;  // CP B
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.A, a, "CP ne modifie pas A");
        ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_N), "CP : N=1");
    }
    
    // ADD HL,rp (09, 19, 29, 39)
    {
        uint32_t hl = 0x1234;
        uint32_t bc = 0x0100;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.HL = static_cast<uint16_t>(hl);
        cpu.BC = static_cast<uint16_t>(bc);
        mem.data[0x1000] = 0x09;  // ADD HL,BC
        
        execute_opcode(&cpu);
        
        uint32_t result = hl + bc;
        ZEX_ASSERT_EQ(cpu.HL, static_cast<uint16_t>(result & 0xFFFF), "ADD HL,BC");
    }
    
    // INC r et DEC r
    {
        uint8_t b_val = 0x50;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = b_val;
        mem.data[0x1000] = 0x04;  // INC B
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(b_val + 1);
        ZEX_ASSERT_EQ(cpu.B, result, "INC B");
    }
    
    {
        uint8_t b_val = 0x50;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = b_val;
        mem.data[0x1000] = 0x05;  // DEC B
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(b_val - 1);
        ZEX_ASSERT_EQ(cpu.B, result, "DEC B");
    }
    
    // INC rr et DEC rr (03, 0B, 13, 1B, 23, 2B, 33, 3B)
    {
        uint16_t bc_val = 0x1234;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = bc_val;
        mem.data[0x1000] = 0x03;  // INC BC
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.BC, static_cast<uint16_t>(bc_val + 1), "INC BC");
    }
    
    {
        uint16_t bc_val = 0x1234;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = bc_val;
        mem.data[0x1000] = 0x0B;  // DEC BC
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.BC, static_cast<uint16_t>(bc_val - 1), "DEC BC");
    }
}

// ============================================================================
// ZEXDOC: Manipulation de bits documentée (AND, OR, XOR)
// ============================================================================

void test_zexdoc_bitmanip() {
    std::cout << "\n--- ZEXDOC: Manipulation bits ---" << std::endl;
    
    // AND r (A0-A7, AF)
    {
        uint8_t a = 0xAA;
        uint8_t b = 0xF0;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.B = b;
        mem.data[0x1000] = 0xA0;  // AND B
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(a & b);
        ZEX_ASSERT_EQ(cpu.A, result, "AND B résultat");
    }
    
    // OR r (B0-B7, BF)
    {
        uint8_t a = 0xAA;
        uint8_t c = 0x55;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.C = c;
        mem.data[0x1000] = 0xB1;  // OR C
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(a | c);
        ZEX_ASSERT_EQ(cpu.A, result, "OR C résultat");
    }
    
    // XOR D — opcode 0xAA (XOR D)
    {
        uint8_t a = 0xAA;
        uint8_t d = 0xFF;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a;
        cpu.D = d;
        mem.data[0x1000] = 0xAA;  // XOR D (opcode 0xAA)
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(a ^ d);
        ZEX_ASSERT_EQ(cpu.A, result, "XOR D résultat");
    }
}

// ============================================================================
// ZEXDOC: Sauts documentés (JP, JR, CALL, RET)
// ============================================================================

void test_zexdoc_jumps() {
    std::cout << "\n--- ZEXDOC: Sauts ---" << std::endl;
    
    // JP nn (C3)
    {
        uint16_t addr = 0x5678;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0xC3;
        mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, addr, "JP nn");
    }
    
    // JP cc,nn (C2, CA, D2, DA, E2, EA, F2, FA)
    {
        uint16_t target = 0x9ABC;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.F = 0;  // Z=0
        mem.data[0x1000] = 0xC2;  // JP NZ,nn
        mem.data[0x1001] = static_cast<uint8_t>(target & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((target >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, target, "JP NZ,nn pris");
    }
    
    // JR d (18)
    {
        int8_t disp = 5;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t base_pc = 0x1000;
        cpu.PC = base_pc;
        mem.data[base_pc] = 0x18;
        mem.data[base_pc + 1] = static_cast<uint8_t>(disp);
        
        execute_opcode(&cpu);
        
        int32_t expected_pc = static_cast<int32_t>(base_pc) + 2 + static_cast<int32_t>(disp);
        ZEX_ASSERT_EQ(cpu.PC, static_cast<uint16_t>(expected_pc), "JR d");
    }
    
    // CALL nn (CD)
    {
        uint16_t addr = 0xDEF0;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        mem.data[0x1000] = 0xCD;
        mem.data[0x1001] = static_cast<uint8_t>(addr & 0xFF);
        mem.data[0x1002] = static_cast<uint8_t>((addr >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, addr, "CALL nn");
    }
    
    // RET (C9) — lit BAS à SP, HAUT à SP+1, puis SP+=2
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t ret_addr = 0x1234;
        // Avant RET: SP pointe sur le BAS du mot empilé
        cpu.PC = 0x1003;
        cpu.SP = 0xFFFA;  // SP avant RET (pointe sur le BAS)
        mem.data[0xFFFA] = static_cast<uint8_t>(ret_addr & 0xFF);          // BAS à SP
        mem.data[0xFFFB] = static_cast<uint8_t>((ret_addr >> 8) & 0xFF);   // HAUT à SP+1
        mem.data[0x1003] = 0xC9;  // RET (à l'adresse où PC pointe)
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, ret_addr, "RET");
    }
}

// ============================================================================
// ZEXDOC: RST documentés
// ============================================================================

void test_zexdoc_rst() {
    std::cout << "\n--- ZEXDOC: RST ---" << std::endl;
    
    uint16_t addresses[] = {0x00, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38};
    
    for (int i = 0; i < 8; i++) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFE;
        mem.data[0x1000] = static_cast<uint8_t>(0xC7 + (i * 8));
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.PC, addresses[i], "RST");
    }
}

// ============================================================================
// ZEXDOC: Pile documentée (PUSH, POP, EX SP,HL)
// ============================================================================

void test_zexdoc_stack() {
    std::cout << "\n--- ZEXDOC: Pile ---" << std::endl;
    
    // PUSH BC (C5) — HAUT écrit en premier à --SP, BAS écrit ensuite à --SP
    {
        uint16_t bc = 0x5678;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFF;
        cpu.BC = bc;
        mem.data[0x1000] = 0xC5;
        
        execute_opcode(&cpu);
        
        // Après PUSH: SP = 0xFFFD (décrémenté de 2 depuis 0xFFFF)
        ZEX_ASSERT_EQ(cpu.SP, static_cast<uint16_t>(0xFFFD), "PUSH BC : SP-2");
        
        // HAUT (0x56=B) écrit à --SP=0xFFFF, BAS (0x78=C) écrit à --SP=0xFFFE
        // Après PUSH SP=0xFFFD, donc lire mem[SP+1]=mem[0xFFFE] et mem[SP]=mem[0xFFFD]
        uint8_t hi = mem.read(cpu.SP + 1);  // haut à SP+1 = 0xFFFE
        uint8_t lo = mem.read(cpu.SP);      // bas à SP = 0xFFFD
        uint16_t val = static_cast<uint16_t>(hi << 8) | lo;
        ZEX_ASSERT_EQ(val, bc, "PUSH BC : valeur sauvegardée");
    }
    
    // POP BC (C1) — lit BAS à SP, HAUT à SP+1, puis SP+=2
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t bc = 0x0CEF;
        // Avant POP: SP pointe sur le BAS du mot empilé
        mem.data[0xFFFA] = static_cast<uint8_t>(bc & 0xFF);          // BAS à SP (adresse courante)
        mem.data[0xFFFB] = static_cast<uint8_t>((bc >> 8) & 0xFF);   // HAUT à SP+1
        
        cpu.PC = 0x1000;
        cpu.SP = 0xFFFA;  // SP avant POP (POP lira BAS à SP=0xFFFA, HAUT à SP+1=0xFFFB, puis SP+=2→0xFFFC)
        mem.data[0x1000] = 0xC1;  // POP BC
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.BC, bc, "POP BC");
    }
}

// ============================================================================
// ZEXDOC: Préfixe CB — Rotations et BIT documentées
// ============================================================================

void test_zexdoc_cb() {
    std::cout << "\n--- ZEXDOC CB: Rotations/BIT ---" << std::endl;
    
    // RLC B (CB 00)
    {
        uint8_t val = 0x81;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = val;
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x00;  // RLC B
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 0x80) != 0;
        uint8_t result = static_cast<uint8_t>((v << 1) | (carry_out ? 1 : 0));
        
        ZEX_ASSERT_EQ(cpu.B, result, "RLC B");
    }
    
    // RRC A (CB 0F)
    {
        uint8_t val = 0x81;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = val;
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x0F;  // RRC A
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 1) != 0;
        uint8_t result = static_cast<uint8_t>((v >> 1) | (carry_out ? 0x80 : 0));
        
        ZEX_ASSERT_EQ(cpu.A, result, "RRC A");
    }
    
    // RL C (CB 11) — bit7→C, bits[6:0]→bits[7:1], C_flag_ancien→bit0
    // Carry DOIT être écrit dans cpu->F, pas juste variable locale!
    {
        uint8_t val = 0x00;  // C=0x00
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.C = val;
        cpu.F = FLAG_C;  // ← Carry écrit dans les flags!
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x11;  // RL C (opcode CB 11, pas CB 02!)
        
        execute_opcode(&cpu);
        
        // bit7(0)→C, bits[6:0](0000000)→bits[7:1], carry_in(1)→bit0 → 00000001b = 0x01
        uint8_t result = static_cast<uint8_t>(((val << 1) & 0xFE) | 1);
        ZEX_ASSERT_EQ(cpu.C, result, "RL C");
    }
    
    // RR B (CB 18) — bit0→C, bits[7:1]→bits[6:0], C_flag_ancien→bit7
    // Carry DOIT être écrit dans cpu->F!
    {
        uint8_t val = 0x02;  // B=0x02
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = val;
        cpu.F = FLAG_C;  // ← Carry écrit dans les flags!
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x18;  // RR B (opcode CB 18)
        
        execute_opcode(&cpu);
        
        // bit0(0)→C, bits[7:1](0000001)→bits[6:0], carry_in(1)→bit7 → 10000001b = 0x81
        uint8_t result = static_cast<uint8_t>((val >> 1) | 0x80);
        ZEX_ASSERT_EQ(cpu.B, result, "RR B");
    }
    
    // BIT b,r (CB 40-FF avec bits 3-5 = bit number)
    {
        uint8_t val = 0x40;  // Bit 6 set
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = val;
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x45;  // BIT 5,B (bit 5 should be 0)
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.B, val, "BIT B : B inchangé");
    }
}

// ============================================================================
// ZEXDOC: Préfixe ED — Instructions documentées
// ============================================================================

void test_zexdoc_ed() {
    std::cout << "\n--- ZEXDOC ED: Instructions ---" << std::endl;
    
    // IM 0 (ED 46) et IM 1 (ED 56)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IM = 0;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x46;  // IM 0
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IM, 0, "IM 0");
    }
    
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IM = 0;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x56;  // IM 1
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IM, 1, "IM 1");
    }
    
    // IM 2 (ED 5E)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IM = 1;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x5E;  // IM 2
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IM, 2, "IM 2");
    }
    
    // NEG (ED 44)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = 0x30;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x44;  // NEG
        
        execute_opcode(&cpu);
        
        int8_t result = static_cast<int8_t>(0) - static_cast<int8_t>(0x30);
        ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "NEG");
    }
    
    // RLD (ED 6F) — nibble bas A ← (HL) nibble haut, (HL) nibble haut ← A nibble bas
    {
        uint8_t a_val = 0xA1;   // A=1010_0001b, nibble haut=A, nibble bas=1
        uint8_t mem_val = 0x34; // (HL)=0011_0100b, nibble haut=3, nibble bas=4
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = a_val;
        cpu.HL = 0x2000;
        mem.data[0x2000] = mem_val;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x6F;  // RLD
        
        execute_opcode(&cpu);
        
        // new_A = (A & 0xF0) | ((HL) >> 4)     = 0xA0 | 0x03 = 0xA3
        uint8_t result_a = static_cast<uint8_t>((a_val & 0xF0) | (mem_val >> 4));       // 0xA3
        
        ZEX_ASSERT_EQ(cpu.A, result_a, "RLD A");
    }
}

// ============================================================================
// ZEXDOC: Préfixe DD/FD — Instructions documentées IX/IY
// ============================================================================

void test_zexdoc_dd_fd() {
    std::cout << "\n--- ZEXDOC DD/FD: IX/IY ---" << std::endl;
    
    // LD IX,nn (DD 21)
    {
        uint8_t lo = 0x34;
        uint8_t hi = 0x12;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x21;
        mem.data[0x1002] = lo;
        mem.data[0x1003] = hi;
        
        execute_opcode(&cpu);
        
        uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
        ZEX_ASSERT_EQ(cpu.IX, expected, "LD IX,nn");
    }
    
    // INC IX (DD 23) et DEC IX (DD 2B)
    {
        uint16_t ix = 0x1234;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = ix;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x23;  // INC IX
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, static_cast<uint16_t>(ix + 1), "INC IX");
    }
    
    {
        uint16_t ix = 0x1234;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = ix;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x2B;  // DEC IX
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IX, static_cast<uint16_t>(ix - 1), "DEC IX");
    }
    
    // ADD IX,BC (DD 09)
    {
        uint32_t ix = 0x5780;
        uint32_t bc = 0x0A00;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = static_cast<uint16_t>(ix);
        cpu.BC = static_cast<uint16_t>(bc);
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x09;  // ADD IX,BC
        
        execute_opcode(&cpu);
        
        uint32_t result = ix + bc;
        ZEX_ASSERT_EQ(cpu.IX, static_cast<uint16_t>(result & 0xFFFF), "ADD IX,BC");
    }
    
    // LD r,(IX+d) — lire mémoire à adresse IX+disp, stocker dans r
    {
        int8_t disp = 5;  // déplacement positif +5
        uint8_t val = 0xAB;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IX = 0x2000;
        // Adresse calculée: IX + disp = 0x2000 + 5 = 0x2005
        mem.data[0x2005] = val;
        mem.data[0x1000] = 0xDD;
        mem.data[0x1001] = 0x66;  // LD H,(IX+d) — opcode DD 66 XX
        mem.data[0x1002] = static_cast<uint8_t>(disp);  // disp=5
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.H, static_cast<uint8_t>(val), "LD H,(IX+d)");
    }
    
    // LD IY,nn (FD 21)
    {
        uint8_t lo = 0x78;
        uint8_t hi = 0x56;
        
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        mem.data[0x1000] = 0xFD;
        mem.data[0x1001] = 0x21;
        mem.data[0x1002] = lo;
        mem.data[0x1003] = hi;
        
        execute_opcode(&cpu);
        
        uint16_t expected = static_cast<uint16_t>((hi << 8) | lo);
        ZEX_ASSERT_EQ(cpu.IY, expected, "LD IY,nn");
    }
}

// ============================================================================
// Fonction principale : créer le suite de tests ZEXDOC
// ============================================================================

ZexTestSuite* create_zexdoc_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXDOC");
    
    // Ajouter tous les sous-tests ZEXDOC
    suite->add(test_zexdoc_misc);
    suite->add(test_zexdoc_ld);
    suite->add(test_zexdoc_arith);
    suite->add(test_zexdoc_bitmanip);
    suite->add(test_zexdoc_jumps);
    suite->add(test_zexdoc_rst);
    suite->add(test_zexdoc_stack);
    suite->add(test_zexdoc_cb);
    suite->add(test_zexdoc_ed);
    suite->add(test_zexdoc_dd_fd);
    
    return suite;
}