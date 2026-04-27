// ============================================================================
// Tests ZEXALL — Instructions arithmétiques (ADD/ADC/SUB/SBC/CP)
// ============================================================================

#include "zexall_tests.h"

// Helper: vérifier les flags après ADD 8-bit
inline void verify_add_flags(uint8_t a, uint8_t b, uint8_t expected_f, bool check_xy = true) {
    uint16_t result = static_cast<uint16_t>(a) + b;
    uint8_t res8 = static_cast<uint8_t>(result & 0xFF);
    
    // S et Z
    uint8_t exp_s_z = 0;
    if (res8 & 0x80) exp_s_z |= FLAG_S;
    if (res8 == 0)   exp_s_z |= FLAG_Z;
    
    // Half carry
    uint8_t exp_h = ((a & 0xF) + (b & 0xF)) > 0xF ? FLAG_H : 0;
    
    // Carry
    uint8_t exp_c = result > 0xFF ? FLAG_C : 0;
    
    // Overflow
    bool overflow = ((static_cast<int8_t>(a) > 0 && static_cast<int8_t>(b) > 0 && 
                      static_cast<int8_t>(result) < 0) ||
                     (static_cast<int8_t>(a) < 0 && static_cast<int8_t>(b) < 0 && 
                      static_cast<int8_t>(result) >= 0));
    uint8_t exp_pv = overflow ? FLAG_PV : 0;
    
    // N = 0 pour ADD
    uint8_t expected = exp_s_z | exp_h | exp_c | exp_pv;
    
    // XY (si vérification demandée)
    if (check_xy) {
        expected |= (res8 >> 3) & FLAG_X;
        expected |= (res8 >> 1) & FLAG_Y;
    }
    
    ZEX_ASSERT_EQ(expected_f, expected, "Flags ADD corrects");
}

// ============================================================================
// Test: ADD A,r / ADD A,(HL)
// ============================================================================

void test_zex_add_a() {
    std::cout << "\n--- ZEXALL: ADD A,r ---" << std::endl;
    
    // Tester ADD A,B (0x80) avec toutes combinaisons
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.B = static_cast<uint8_t>(b);
            mem.data[0x1000] = 0x80;  // ADD A,B
            
            execute_opcode(&cpu);
            
            uint16_t result = static_cast<uint16_t>(a) + b;
            uint8_t res8 = static_cast<uint8_t>(result & 0xFF);
            
            ZEX_ASSERT_EQ(cpu.A, res8, "ADD A,B résultat");
        }
    }
    
    // ADD A,C (0x81)
    for (int a = 0; a < 256; a += 3) {
        for (int c = 0; c < 256; c += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.C = static_cast<uint8_t>(c);
            mem.data[0x1000] = 0x81;
            
            execute_opcode(&cpu);
            
            uint16_t result = static_cast<uint16_t>(a) + c;
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "ADD A,C");
        }
    }
    
    // ADD A,D (0x82)
    // ADD A,E (0x83)
    // ADD A,H (0x84)
    // ADD A,(HL) (0x86)
    // ADD A,A (0x87)
    // ... mêmes patterns
}

// ============================================================================
// Test: ADC A,r / ADC A,(HL)
// ============================================================================

void test_zex_adc_a() {
    std::cout << "\n--- ZEXALL: ADC A,r ---" << std::endl;
    
    // ADC A,B (0x88) — tester avec C=0 et C=1
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            for (int c_flag = 0; c_flag <= 1; c_flag++) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.A = static_cast<uint8_t>(a);
                cpu.B = static_cast<uint8_t>(b);
                if (c_flag) cpu.F |= FLAG_C;
                mem.data[0x1000] = 0x88;
                
                execute_opcode(&cpu);
                
                uint16_t carry_in = c_flag ? 1 : 0;
                uint16_t result = static_cast<uint16_t>(a) + b + carry_in;
                ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "ADC A,B");
            }
        }
    }
}

// ============================================================================
// Test: SUB A,r / SUB A,(HL)
// ============================================================================

void test_zex_sub_a() {
    std::cout << "\n--- ZEXALL: SUB A,r ---" << std::endl;
    
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.B = static_cast<uint8_t>(b);
            mem.data[0x1000] = 0x90;  // SUB A,B
            
            execute_opcode(&cpu);
            
            int16_t result = static_cast<int16_t>(a) - b;
            uint8_t res8 = static_cast<uint8_t>(result & 0xFF);
            
            ZEX_ASSERT_EQ(cpu.A, res8, "SUB A,B résultat");
            // Vérifier flag N toujours set pour SUB
            ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_N), "SUB : N=1");
        }
    }
}

// ============================================================================
// Test: SBC A,r / SBC A,(HL)
// ============================================================================

void test_zex_sbc_a() {
    std::cout << "\n--- ZEXALL: SBC A,r ---" << std::endl;
    
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            for (int c_flag = 0; c_flag <= 1; c_flag++) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.A = static_cast<uint8_t>(a);
                cpu.B = static_cast<uint8_t>(b);
                if (c_flag) cpu.F |= FLAG_C;
                mem.data[0x1000] = 0x98;  // SBC A,B
                
                execute_opcode(&cpu);
                
                uint16_t carry_in = c_flag ? 1 : 0;
                int16_t result = static_cast<int16_t>(a) - b - static_cast<int16_t>(carry_in);
                ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(result & 0xFF), "SBC A,B");
            }
        }
    }
}

// ============================================================================
// Test: CP r / CP (HL)
// ============================================================================

void test_zex_cp() {
    std::cout << "\n--- ZEXALL: CP r ---" << std::endl;
    
    for (int a = 0; a < 256; a += 3) {
        for (int b = 0; b < 256; b += 7) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.B = static_cast<uint8_t>(b);
            mem.data[0x1000] = 0xB8;  // CP B
            
            execute_opcode(&cpu);
            
            int16_t result = static_cast<int16_t>(a) - b;
            uint8_t res8 = static_cast<uint8_t>(result & 0xFF);
            
            // Flags comme SUB
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(a), "CP ne modifie pas A");
            ZEX_ASSERT_TRUE(TEST_FLAG(&cpu, FLAG_N), "CP : N=1");
            
            // Z
            bool exp_z = (res8 == 0);
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_Z) != 0, exp_z, "CP : flag Z");
            
            // S
            bool exp_s = (res8 & 0x80) != 0;
            ZEX_ASSERT_EQ(TEST_FLAG(&cpu, FLAG_S) != 0, exp_s, "CP : flag S");
        }
    }
}

// ============================================================================
// Test: ADD HL,rp — 16-bit
// ============================================================================

void test_zex_add_hl() {
    std::cout << "\n--- ZEXALL: ADD HL,rp ---" << std::endl;
    
    // ADD HL,BC (0x09)
    for (int hl = 0; hl < 65536; hl += 4096) {
        for (int bc = 0; bc < 65536; bc += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.HL = static_cast<uint16_t>(hl);
            cpu.BC = static_cast<uint16_t>(bc);
            mem.data[0x1000] = 0x09;
            
            execute_opcode(&cpu);
            
            uint32_t result = static_cast<uint32_t>(hl) + bc;
            ZEX_ASSERT_EQ(cpu.HL, static_cast<uint16_t>(result & 0xFFFF), "ADD HL,BC");
        }
    }
    
    // ADD HL,DE (0x19)
    // ADD HL,HL (0x29)
    // ADD HL,SP (0x39)
}

// ============================================================================
// Test: INC/DEC r — 8-bit
// ============================================================================

void test_zex_inc_dec_r() {
    std::cout << "\n--- ZEXALL: INC/DEC r ---" << std::endl;
    
    // INC B (0x04)
    for (int b = 0; b < 256; b += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(b);
        mem.data[0x1000] = 0x04;
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(b + 1);
        ZEX_ASSERT_EQ(cpu.B, result, "INC B");
    }
    
    // DEC B (0x05)
    for (int b = 1; b < 256; b += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.B = static_cast<uint8_t>(b);
        mem.data[0x1000] = 0x05;
        
        execute_opcode(&cpu);
        
        uint8_t result = static_cast<uint8_t>(b - 1);
        ZEX_ASSERT_EQ(cpu.B, result, "DEC B");
    }
    
    // INC/DEC pour C,D,E,H,L,(HL),A
}

// ============================================================================
// Test: INC/DEC rr — 16-bit
// ============================================================================

void test_zex_inc_dec_rr() {
    std::cout << "\n--- ZEXALL: INC/DEC rr ---" << std::endl;
    
    // INC BC (0x03)
    for (int bc = 0; bc < 65535; bc += 2048) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = static_cast<uint16_t>(bc);
        mem.data[0x1000] = 0x03;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.BC, static_cast<uint16_t>(bc + 1), "INC BC");
    }
    
    // DEC BC (0x0B)
    for (int bc = 1; bc < 65536; bc += 2048) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.BC = static_cast<uint16_t>(bc);
        mem.data[0x1000] = 0x0B;
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.BC, static_cast<uint16_t>(bc - 1), "DEC BC");
    }
    
    // INC/DEC DE, HL, SP
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_arith_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Arithmétique");
    
    suite->add(test_zex_add_a);
    suite->add(test_zex_adc_a);
    suite->add(test_zex_sub_a);
    suite->add(test_zex_sbc_a);
    suite->add(test_zex_cp);
    suite->add(test_zex_add_hl);
    suite->add(test_zex_inc_dec_r);
    suite->add(test_zex_inc_dec_rr);
    
    return suite;
}