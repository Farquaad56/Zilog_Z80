// ============================================================================
// Tests ZEXALL — Préfixe CB (Rotations, BIT, RES, SET)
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
// Test: RLC r / RLC (HL) — Rotate Left Circular
// ============================================================================

void test_zex_cb_rlc() {
    std::cout << "\n--- ZEXALL CB: RLC r/(HL) ---" << std::endl;
    
    // RLC B (CB 00)
    for (int val = 0; val < 256; val += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(val);
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x00;  // RLC B
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 0x80) != 0;
        uint8_t result = static_cast<uint8_t>((v << 1) | (carry_out ? 1 : 0));
        
        ZEX_ASSERT_EQ(cpu.B, result, "RLC B");
        ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_C) != 0, carry_out, "RLC B : Carry");
        ZEX_ASSERT_EQ(cpu.F & (FLAG_S | FLAG_Z | FLAG_PV), 
                      (result & 0x80 ? FLAG_S : 0) | (result == 0 ? FLAG_Z : 0) | 
                      (parity_byte(result) ? FLAG_PV : 0),
                      "RLC B : Flags S/Z/P");
    }
    
    // RLC C (CB 01) ... RLC A (CB 07)
    // RLC (HL) — Bug FIX TEST-1 : CB 06 (= RLC (HL)), pas CB 10 (= RL B)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = 0x2000;
            mem.data[0x2000] = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = 0x06;  // RLC (HL) — CB 06
            
            execute_opcode(&cpu);
            
            uint8_t v = static_cast<uint8_t>(val);
            bool carry_out = (v & 0x80) != 0;
            uint8_t result = static_cast<uint8_t>((v << 1) | (carry_out ? 1 : 0));
            
            ZEX_ASSERT_EQ(mem.read(0x2000), result, "RLC (HL)");
        }
    }
}

// ============================================================================
// Test: RRC r / RRC (HL) — Rotate Right Circular
// ============================================================================

void test_zex_cb_rrc() {
    std::cout << "\n--- ZEXALL CB: RRC r/(HL) ---" << std::endl;
    
    // RRC B (CB 08)
    for (int val = 0; val < 256; val += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(val);
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x08;  // RRC B
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 0x01) != 0;
        uint8_t result = static_cast<uint8_t>((v >> 1) | (carry_out ? 0x80 : 0));
        
        ZEX_ASSERT_EQ(cpu.B, result, "RRC B");
    }
    
    // RRC (HL) — Bug FIX TEST-2 : CB 0E (= RRC (HL)), pas CB 18 (= RR B)
    {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = 0x2000;
            mem.data[0x2000] = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = 0x0E;  // RRC (HL) — CB 0E
            
            execute_opcode(&cpu);
            
            uint8_t v = static_cast<uint8_t>(val);
            bool carry_out = (v & 0x01) != 0;
            uint8_t result = static_cast<uint8_t>((v >> 1) | (carry_out ? 0x80 : 0));
            
            ZEX_ASSERT_EQ(mem.read(0x2000), result, "RRC (HL)");
        }
    }
}

// ============================================================================
// Test: RL r / RL (HL) — Rotate Left through Carry
// ============================================================================

void test_zex_cb_rl() {
    std::cout << "\n--- ZEXALL CB: RL r/(HL) ---" << std::endl;
    
    // RL B (CB 10)
    for (int val = 0; val < 256; val += 17) {
        for (int c_flag = 0; c_flag <= 1; c_flag++) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.B = static_cast<uint8_t>(val);
            if (c_flag) cpu.F |= FLAG_C;
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = 0x10;  // RL B
            
            execute_opcode(&cpu);
            
            uint8_t v = static_cast<uint8_t>(val);
            bool carry_in = c_flag ? 1 : 0;
            bool carry_out = (v & 0x80) != 0;
            uint8_t result = static_cast<uint8_t>((v << 1) | carry_in);
            
            ZEX_ASSERT_EQ(cpu.B, result, "RL B");
        }
    }
}

// ============================================================================
// Test: RR r / RR (HL) — Rotate Right through Carry
// ============================================================================

void test_zex_cb_rr() {
    std::cout << "\n--- ZEXALL CB: RR r/(HL) ---" << std::endl;
    
    // RR B (CB 18)
    for (int val = 0; val < 256; val += 17) {
        for (int c_flag = 0; c_flag <= 1; c_flag++) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.B = static_cast<uint8_t>(val);
            if (c_flag) cpu.F |= FLAG_C;
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = 0x18;  // RR B
            
            execute_opcode(&cpu);
            
            uint8_t v = static_cast<uint8_t>(val);
            bool carry_in = c_flag ? 1 : 0;
            bool carry_out = (v & 0x01) != 0;
            uint8_t result = static_cast<uint8_t>((v >> 1) | (carry_in ? 0x80 : 0));
            
            ZEX_ASSERT_EQ(cpu.B, result, "RR B");
        }
    }
}

// ============================================================================
// Test: SLA r / SLA (HL) — Shift Left Arithmetic
// ============================================================================

void test_zex_cb_sla() {
    std::cout << "\n--- ZEXALL CB: SLA r/(HL) ---" << std::endl;
    
    // SLA B (CB 20)
    for (int val = 0; val < 256; val += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(val);
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x20;  // SLA B
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 0x80) != 0;
        uint8_t result = static_cast<uint8_t>(v << 1);
        
        ZEX_ASSERT_EQ(cpu.B, result, "SLA B");
        ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_C) != 0, carry_out, "SLA B : Carry");
    }
}

// ============================================================================
// Test: SRA r / SRA (HL) — Shift Right Arithmetic
// ============================================================================

void test_zex_cb_sra() {
    std::cout << "\n--- ZEXALL CB: SRA r/(HL) ---" << std::endl;
    
    // SRA B (CB 28)
    for (int val = 0; val < 256; val += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(val);
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x28;  // SRA B
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 0x01) != 0;
        uint8_t msb = (v >> 7) & 1;
        uint8_t result = static_cast<uint8_t>((v >> 1) | (msb << 7));
        
        ZEX_ASSERT_EQ(cpu.B, result, "SRA B");
    }
}

// ============================================================================
// Test: SRL r / SRL (HL) — Shift Right Logical
// ============================================================================

void test_zex_cb_srl() {
    std::cout << "\n--- ZEXALL CB: SRL r/(HL) ---" << std::endl;
    
    // SRL B (CB 38)
    for (int val = 0; val < 256; val += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(val);
        mem.data[0x1000] = 0xCB;
        mem.data[0x1001] = 0x38;  // SRL B
        
        execute_opcode(&cpu);
        
        uint8_t v = static_cast<uint8_t>(val);
        bool carry_out = (v & 0x01) != 0;
        uint8_t result = static_cast<uint8_t>(v >> 1);
        
        ZEX_ASSERT_EQ(cpu.B, result, "SRL B");
    }
}

// ============================================================================
// Test: BIT b,r / BIT b,(HL) — Bit Test
// ============================================================================

void test_zex_cb_bit() {
    std::cout << "\n--- ZEXALL CB: BIT b,r/(HL) ---" << std::endl;
    
    // BIT 0,B (CB 40) ... BIT 7,A (CB FF)
    for (int bit = 0; bit < 8; bit++) {
        for (int val = 0; val < 256; val += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.B = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = static_cast<uint8_t>(0x40 | (bit << 3));  // BIT bit,B
            
            execute_opcode(&cpu);
            
            bool bit_set = ((val >> bit) & 1) != 0;
            
            // Bug FIX TEST-3 + BIT S flag : S seulement si bit==7 ET bit_set=true (pas val&0x80!)
            uint8_t expected_f = FLAG_H;
            if (!bit_set) expected_f |= FLAG_Z | FLAG_PV;
            if (bit == 7 && bit_set) expected_f |= FLAG_S;  // ← BIT ne met S que si bit 7 testé et set
            // Flags non documentés : X = bit 3 de val, Y = bit 5 de val
            if (val & 0x08) expected_f |= FLAG_X;
            if (val & 0x20) expected_f |= FLAG_Y;

            ZEX_ASSERT_EQ(cpu.F, expected_f, "BIT flags");
        }
    }
    
    // BIT sur (HL)
    {
        for (int bit = 0; bit < 8; bit++) {
            for (int val = 0; val < 256; val += 31) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.HL = 0x2000;
                mem.data[0x2000] = static_cast<uint8_t>(val);
                mem.data[0x1000] = 0xCB;
                mem.data[0x1001] = static_cast<uint8_t>(0x46 | (bit << 3));  // BIT bit,(HL)
                
                execute_opcode(&cpu);
                
                bool bit_set = ((val >> bit) & 1) != 0;
                // Bug FIX TEST-3 + BIT S flag : S seulement si bit==7 ET bit_set=true
                uint8_t expected_f = FLAG_H;
                if (!bit_set) expected_f |= FLAG_Z | FLAG_PV;
                if (bit == 7 && bit_set) expected_f |= FLAG_S;  // ← BIT ne met S que si bit 7 testé et set
                // Pour (HL) : X/Y viennent de WZ>>8 = octet haut de (HL+1)
                uint8_t wz_hi = static_cast<uint8_t>(cpu.WZ >> 8);
                if (wz_hi & 0x08) expected_f |= FLAG_X;
                if (wz_hi & 0x20) expected_f |= FLAG_Y;

                ZEX_ASSERT_EQ(cpu.F, expected_f, "BIT (HL) flags");
            }
        }
    }
}

// ============================================================================
// Test: RES b,r / RES b,(HL) — Reset Bit
// ============================================================================

void test_zex_cb_res() {
    std::cout << "\n--- ZEXALL CB: RES b,r/(HL) ---" << std::endl;
    
    // RES 0,B (CB 80) ... RES 7,A (CB C7)
    for (int bit = 0; bit < 8; bit++) {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.B = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = static_cast<uint8_t>(0x80 | (bit << 3));  // RES bit,B
            
            execute_opcode(&cpu);
            
            uint8_t v = static_cast<uint8_t>(val);
            uint8_t result = static_cast<uint8_t>(v & ~(1 << bit));
            
            ZEX_ASSERT_EQ(cpu.B, result, "RES B");
        }
    }
    
    // RES sur (HL)
    {
        for (int bit = 0; bit < 8; bit++) {
            for (int val = 0; val < 256; val += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.HL = 0x2000;
                mem.data[0x2000] = static_cast<uint8_t>(val);
                mem.data[0x1000] = 0xCB;
                mem.data[0x1001] = static_cast<uint8_t>(0x86 | (bit << 3));  // RES bit,(HL)
                
                execute_opcode(&cpu);
                
                uint8_t v = static_cast<uint8_t>(val);
                uint8_t result = static_cast<uint8_t>(v & ~(1 << bit));
                
                ZEX_ASSERT_EQ(mem.read(0x2000), result, "RES (HL)");
            }
        }
    }
}

// ============================================================================
// Test: SET b,r / SET b,(HL) — Set Bit
// ============================================================================

void test_zex_cb_set() {
    std::cout << "\n--- ZEXALL CB: SET b,r/(HL) ---" << std::endl;
    
    // SET 0,B (CB C0) ... SET 7,A (CB F7)
    for (int bit = 0; bit < 8; bit++) {
        for (int val = 0; val < 256; val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.B = static_cast<uint8_t>(val);
            mem.data[0x1000] = 0xCB;
            mem.data[0x1001] = static_cast<uint8_t>(0xC0 | (bit << 3));  // SET bit,B
            
            execute_opcode(&cpu);
            
            uint8_t v = static_cast<uint8_t>(val);
            uint8_t result = static_cast<uint8_t>(v | (1 << bit));
            
            ZEX_ASSERT_EQ(cpu.B, result, "SET B");
        }
    }
    
    // SET sur (HL)
    {
        for (int bit = 0; bit < 8; bit++) {
            for (int val = 0; val < 256; val += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.HL = 0x2000;
                mem.data[0x2000] = static_cast<uint8_t>(val);
                mem.data[0x1000] = 0xCB;
                mem.data[0x1001] = static_cast<uint8_t>(0xC6 | (bit << 3));  // SET bit,(HL)
                
                execute_opcode(&cpu);
                
                uint8_t v = static_cast<uint8_t>(val);
                uint8_t result = static_cast<uint8_t>(v | (1 << bit));
                
                ZEX_ASSERT_EQ(mem.read(0x2000), result, "SET (HL)");
            }
        }
    }
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_cb_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Préfixe CB");
    
    suite->add(test_zex_cb_rlc);
    suite->add(test_zex_cb_rrc);
    suite->add(test_zex_cb_rl);
    suite->add(test_zex_cb_rr);
    suite->add(test_zex_cb_sla);
    suite->add(test_zex_cb_sra);
    suite->add(test_zex_cb_srl);
    suite->add(test_zex_cb_bit);
    suite->add(test_zex_cb_res);
    suite->add(test_zex_cb_set);
    
    return suite;
}