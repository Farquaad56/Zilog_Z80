// ============================================================================
// Tests ZEXALL — Préfixe ED (ADC/SBC HL,rp, LD, LDIR/LDDR, IM, IN/OUT)
// ============================================================================

#include "zexall_tests.h"

// ============================================================================
// Test: ADC HL,rp / SBC HL,rp — 16-bit ADC/SBC
// ============================================================================

void test_zex_adc_sbc_hl_rp() {
    std::cout << "\n--- ZEXALL ED: ADC/SBC HL,rp ---" << std::endl;
    
    // ADC HL,BC (ED 4A) — avec et sans carry
    for (int hl = 0; hl < 65536; hl += 4096) {
        for (int bc = 0; bc < 65536; bc += 4096) {
            for (int c_flag = 0; c_flag <= 1; c_flag++) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.HL = static_cast<uint16_t>(hl);
                cpu.BC = static_cast<uint16_t>(bc);
                if (c_flag) cpu.F |= FLAG_C;
                mem.data[0x1000] = 0xED;
                mem.data[0x1001] = 0x4A;  // ADC HL,BC
                
                execute_opcode(&cpu);
                
                uint32_t result = static_cast<uint32_t>(hl) + bc + (c_flag ? 1 : 0);
                bool carry_out = result > 0xFFFF;
                uint32_t hl_low = static_cast<uint32_t>(hl) & 0xFFF;
                uint32_t bc_low = static_cast<uint32_t>(bc) & 0xFFF;
                bool half_carry = (hl_low + bc_low + c_flag) > 0xFFF;
                
                ZEX_ASSERT_EQ(cpu.HL, static_cast<uint16_t>(result & 0xFFFF), "ADC HL,BC");
                
                // Vérification des flags — Bug FIX TEST-5 : inclure X et Y depuis res_hi + Overflow 16 bits
                uint8_t res_hi = static_cast<uint8_t>((result >> 8) & 0xFF);
                
                // Calcul de l'Overflow (V) pour ADC HL,rp sur 16 bits
                // V=1 si les signes des opérandes sont identiques mais différents du signe du résultat
                bool overflow = ((~(static_cast<uint32_t>(hl) ^ static_cast<uint32_t>(bc)) & 
                                  (static_cast<uint32_t>(hl) ^ result)) & 0x8000) != 0;
                
                uint8_t expected_f = 0;
                if (result & 0x8000) expected_f |= FLAG_S;
                if ((result & 0xFFFF) == 0) expected_f |= FLAG_Z;
                if (carry_out) expected_f |= FLAG_C;
                if (half_carry) expected_f |= FLAG_H;
                if (overflow) expected_f |= FLAG_PV;
                // Flags non documentés : X = bit 3 de res_hi, Y = bit 5 de res_hi
                if (res_hi & 0x08) expected_f |= FLAG_X;
                if (res_hi & 0x20) expected_f |= FLAG_Y;
                ZEX_ASSERT_EQ(cpu.F, expected_f, "ADC HL,BC : flags");
            }
        }
    }
    
    // SBC HL,BC — Bug FIX TEST-4 : ED 42 (= SBC HL,BC), pas ED 52 (= SBC HL,DE)
    for (int hl = 0; hl < 65536; hl += 4096) {
        for (int bc = 0; bc < 65536; bc += 4096) {
            for (int c_flag = 0; c_flag <= 1; c_flag++) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.HL = static_cast<uint16_t>(hl);
                cpu.BC = static_cast<uint16_t>(bc);
                if (c_flag) cpu.F |= FLAG_C;
                mem.data[0x1000] = 0xED;
                mem.data[0x1001] = 0x42;  // SBC HL,BC — ED 42
                
                execute_opcode(&cpu);
                
                uint32_t hl32 = static_cast<uint32_t>(hl);
                uint32_t bc32 = static_cast<uint32_t>(bc);
                uint32_t borrow = c_flag ? 1 : 0;
                bool borrow_out = (hl32 < bc32 + borrow);
                uint32_t result = hl32 - bc32 - borrow;
                bool half_borrow = ((static_cast<uint32_t>(hl) & 0xFFF) < (static_cast<uint32_t>(bc) & 0xFFF) + borrow);
                
                ZEX_ASSERT_EQ(cpu.HL, static_cast<uint16_t>(result & 0xFFFF), "SBC HL,BC");
            }
        }
    }
}

// ============================================================================
// Test: LD (nn),rp / LD rp,(nn) — 16-bit memory access
// ============================================================================

void test_zex_ld_nn_rp() {
    std::cout << "\n--- ZEXALL ED: LD (nn),rp / LD rp,(nn) ---" << std::endl;
    
    // LD (nn),BC (ED 43)
    {
        for (int addr = 0; addr < 65536; addr += 4096) {
            for (int bc = 0; bc < 65536; bc += 4096) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.BC = static_cast<uint16_t>(bc);
                mem.data[0x1000] = 0xED;
                mem.data[0x1001] = 0x43;  // LD (nn),BC
                mem.data[0x1002] = static_cast<uint8_t>(addr & 0xFF);
                mem.data[0x1003] = static_cast<uint8_t>((addr >> 8) & 0xFF);
                
                execute_opcode(&cpu);
                
                uint16_t val = mem.read(addr) | (static_cast<uint16_t>(mem.read(addr + 1)) << 8);
                ZEX_ASSERT_EQ(val, static_cast<uint16_t>(bc), "LD (nn),BC");
            }
        }
    }
    
    // LD BC,(nn) (ED 4B) — FIX: utiliser une adresse de données éloignée de l'opcode pour éviter collision
    {
        for (int bc = 0; bc < 65536; bc += 4096) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            // Opcode à l'adresse 0x1000
            uint16_t pc = 0x1000;
            // Adresse de données éloignée (0x5000) pour éviter collision avec l'opcode
            uint16_t data_addr = 0x5000;
            
            cpu.PC = pc;
            mem.data[pc] = 0xED;
            mem.data[pc + 1] = 0x4B;  // LD BC,(nn)
            mem.data[pc + 2] = static_cast<uint8_t>(data_addr & 0xFF);
            mem.data[pc + 3] = static_cast<uint8_t>((data_addr >> 8) & 0xFF);
            // Écrire la valeur BC à l'adresse de données
            mem.data[data_addr] = static_cast<uint8_t>(bc & 0xFF);
            mem.data[data_addr + 1] = static_cast<uint8_t>((bc >> 8) & 0xFF);
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.BC, static_cast<uint16_t>(bc), "LD BC,(nn)");
        }
    }
    
    // LD (nn),DE (ED 53) / LD DE,(nn) (ED 5B)
    // LD (nn),HL (ED 63) / LD HL,(nn) (ED 6B)
    // LD (nn),SP (ED 73) / LD SP,(nn) (ED 7B)
    // Même pattern, vérification rapide
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        uint16_t addr = 0x5000;
        cpu.PC = 0x1000;
        cpu.HL = 0x1234;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x63;  // LD (nn),HL
        mem.data[0x1002] = static_cast<uint8_t>(addr & 0xFF);
        mem.data[0x1003] = static_cast<uint8_t>((addr >> 8) & 0xFF);
        
        execute_opcode(&cpu);
        
        uint16_t val = mem.read(addr) | (static_cast<uint16_t>(mem.read(addr + 1)) << 8);
        ZEX_ASSERT_EQ(val, 0x1234, "LD (nn),HL");
    }
}

// ============================================================================
// Test: LD I,r / LD R,r / LD r,I / LD r,R
// ============================================================================

void test_zex_ld_ir() {
    std::cout << "\n--- ZEXALL ED: LD I,r / LD R,r / LD r,I / LD r,R ---" << std::endl;
    
    // LD I,A (ED 47)
    {
        for (int a = 0; a < 256; a += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            mem.data[0x1000] = 0xED;
            mem.data[0x1001] = 0x47;  // LD I,A
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.I, static_cast<uint8_t>(a), "LD I,A");
        }
    }
    
    // LD R,A (ED 4F)
    {
        for (int a = 0; a < 256; a += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            mem.data[0x1000] = 0xED;
            mem.data[0x1001] = 0x4F;  // LD R,A
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.R, static_cast<uint8_t>(a), "LD R,A");
        }
    }
    
    // LD A,I (ED 47 avec bit 3=1 → ED 57)
    {
        for (int i = 0; i < 256; i += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.I = static_cast<uint8_t>(i);
            cpu.F = FLAG_Z | FLAG_C;  // Flags préservés sauf PV
            mem.data[0x1000] = 0xED;
            mem.data[0x1001] = 0x57;  // LD A,I
            
            execute_opcode(&cpu);
            
            ZEX_ASSERT_EQ(cpu.A, static_cast<uint8_t>(i), "LD A,I");
            // Flags: S,Z depuis A; PV=parité de I (IFF2→PV); C,H,N préservés
        }
    }
    
    // LD A,R (ED 5F) — Bug FIX TEST-6 : R incrémenté 2 fois par les fetches (ED + 5F)
    {
        for (int r = 0; r < 256; r += 31) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.R = static_cast<uint8_t>(r);
            mem.data[0x1000] = 0xED;
            mem.data[0x1001] = 0x5F;  // LD A,R
            
            execute_opcode(&cpu);
            
            // R a été incrémenté 2 fois (une par fetch ED et 5F)
            uint8_t r_final = static_cast<uint8_t>((r & 0x80) | ((r + 2) & 0x7F));
            ZEX_ASSERT_EQ(cpu.A, r_final, "LD A,R");
        }
    }
}

// ============================================================================
// Test: LDIR / LDDR — Block copy/decrement
// ============================================================================

void test_zex_ldir_lddr() {
    std::cout << "\n--- ZEXALL ED: LDIR / LDDR ---" << std::endl;
    
    // LDIR (ED B0) — copie bloc incrémental — Bug FIX TEST-7 : exécuter bc fois
    {
        for (int bc_count = 1; bc_count <= 16; bc_count++) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.BC = static_cast<uint16_t>(bc_count);
            cpu.HL = 0x2000;
            cpu.DE = 0x3000;
            
            for (int i = 0; i < 256; i++) {
                mem.data[0x2000 + i] = static_cast<uint8_t>(i);
            }
            
            mem.data[0x1000] = 0xED;
            mem.data[0x1001] = 0xB0;  // LDIR
            
            for (int step = 0; step < bc_count; step++) {
                execute_opcode(&cpu);
            }
            
            for (int i = 0; i < bc_count; i++) {
                ZEX_ASSERT_EQ(mem.read(0x3000 + i), static_cast<uint8_t>(i), "LDIR copie");
            }
            
            ZEX_ASSERT_EQ(cpu.BC, 0, "LDIR : BC=0 après fin");
        }
    }
    
    // LDDR (ED B8) — copie bloc décrémental : HL et DE pointent à la FIN du bloc
    {
        for (int bc_count = 1; bc_count <= 16; bc_count++) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            uint16_t pc = 0x1000;
            cpu.PC = pc;
            cpu.BC = static_cast<uint16_t>(bc_count);
            
            // CORRECTION : LDDR décrémente HL et DE. On doit commencer à la FIN du bloc.
            cpu.HL = 0x2000 + bc_count - 1;
            cpu.DE = 0x3000 + bc_count - 1;
            
            // Remplir source à partir de 0x2000
            for (int i = 0; i < 256; i++) {
                mem.data[0x2000 + i] = static_cast<uint8_t>(i);
            }
            
            mem.data[pc] = 0xED;
            mem.data[pc + 1] = 0xB8;  // LDDR
            
            // Exécuter jusqu'à BC=0 (le PC rewind est géré par l'émulateur)
            while (cpu.BC != 0) {
                execute_opcode(&cpu);
            }
            
            // Vérification : LDDR copie en remontant, donc l'ordre final en mémoire
            // est naturellement croissant (0x3000 contient 0, 0x3001 contient 1, etc.)
            for (int i = 0; i < bc_count; i++) {
                ZEX_ASSERT_EQ(mem.read(0x3000 + i), static_cast<uint8_t>(i), "LDDR copie");
            }
            
            ZEX_ASSERT_EQ(cpu.BC, 0, "LDDR : BC=0 après fin");
        }
    }
}

// ============================================================================
// Test: IM 0/1/2 — Interrupt Mode
// ============================================================================

void test_zex_im() {
    std::cout << "\n--- ZEXALL ED: IM 0/1/2 ---" << std::endl;
    
    // IM 0 (ED 46)
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = 1;
        cpu.IM = 1;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x46;  // IM 0
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IM, 0, "IM 0");
    }
    
    // IM 1 (ED 56) — FIX: opcode ED 56 = IM 1, pas ED 5E qui est IM 2
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = 1;
        cpu.IM = 2;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x56;  // IM 1 — opcode correct ED 56
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IM, 1, "IM 1");
    }
    
    // IM 2 (ED 5E) — opcode ED 5E = IM 2
    {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.IFF1 = 1;
        cpu.IM = 0;
        cpu.I = 0x40;
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x5E;  // IM 2 — opcode correct ED 5E
        
        execute_opcode(&cpu);
        
        ZEX_ASSERT_EQ(cpu.IM, 2, "IM 2");
    }
}

// ============================================================================
// Test: NEG — Replace A with 256-A (ADCLIB only)
// ============================================================================

void test_zex_neg() {
    std::cout << "\n--- ZEXALL ED: NEG ---" << std::endl;
    
    // NEG (ED 44)
    for (int a = 0; a < 256; a += 17) {
        Z80 cpu;
        TestMemory mem;
        init_test_cpu(&cpu, &mem);
        
        cpu.PC = 0x1000;
        cpu.A = static_cast<uint8_t>(a);
        mem.data[0x1000] = 0xED;
        mem.data[0x1001] = 0x44;  // NEG
        
        execute_opcode(&cpu);
        
        int16_t result = 256 - a;
        uint8_t res8 = static_cast<uint8_t>(result & 0xFF);
        
        ZEX_ASSERT_EQ(cpu.A, res8, "NEG");
    }
}

// ============================================================================
// Test: RLD / RRD — Rotate nibbles
// ============================================================================

void test_zex_rld_rrd() {
    std::cout << "\n--- ZEXALL ED: RLD / RRD ---" << std::endl;
    
    // RLD (ED 6F) — Rotate Low nibble
    for (int a = 0; a < 256; a += 31) {
        for (int mem_val = 0; mem_val < 256; mem_val += 17) {
            Z80 cpu;
            TestMemory mem;
            init_test_cpu(&cpu, &mem);
            
            cpu.PC = 0x1000;
            cpu.A = static_cast<uint8_t>(a);
            cpu.HL = 0x2000;
            mem.data[0x2000] = static_cast<uint8_t>(mem_val);
            mem.data[0x1000] = 0xED;
            mem.data[0x1001] = 0x6F;  // RLD
            
            execute_opcode(&cpu);
            
            // RLD correct : (HL)[7:4] → A[3:0], A[3:0] → (HL)[3:0]
            uint8_t expected_a = static_cast<uint8_t>((cpu.A & 0xF0) | (mem_val >> 4));
            uint8_t expected_mem = static_cast<uint8_t>(((mem_val & 0x0F) << 4) | (a & 0x0F));
            
            ZEX_ASSERT_EQ(cpu.A, expected_a, "RLD A");
            ZEX_ASSERT_EQ(mem.read(0x2000), expected_mem, "RLD (HL)");
        }
    }
    
    // RRD (ED 67) — Rotate Right nibbles
    {
        for (int a = 0; a < 256; a += 31) {
            for (int mem_val = 0; mem_val < 256; mem_val += 17) {
                Z80 cpu;
                TestMemory mem;
                init_test_cpu(&cpu, &mem);
                
                cpu.PC = 0x1000;
                cpu.A = static_cast<uint8_t>(a);
                cpu.HL = 0x2000;
                mem.data[0x2000] = static_cast<uint8_t>(mem_val);
                mem.data[0x1000] = 0xED;
                mem.data[0x1001] = 0x67;  // RRD
                
                execute_opcode(&cpu);
                
                // RRD correct : (HL)[3:0] → A[7:4], A[7:4] → (HL)[7:4]
                uint8_t expected_a = static_cast<uint8_t>((cpu.A & 0x0F) | ((mem_val & 0x0F) << 4));
                uint8_t expected_mem = static_cast<uint8_t>(((a >> 4) << 4) | (mem_val & 0x0F));
                
                ZEX_ASSERT_EQ(cpu.A, expected_a, "RRD A");
                ZEX_ASSERT_EQ(mem.read(0x2000), expected_mem, "RRD (HL)");
            }
        }
    }
}

// ============================================================================
// Suite de tests principale
// ============================================================================

ZexTestSuite* create_zexall_ed_tests() {
    ZexTestSuite* suite = new ZexTestSuite("ZEXALL — Préfixe ED");
    
    suite->add(test_zex_adc_sbc_hl_rp);
    suite->add(test_zex_ld_nn_rp);
    suite->add(test_zex_ld_ir);
    suite->add(test_zex_ldir_lddr);
    suite->add(test_zex_im);
    suite->add(test_zex_neg);
    suite->add(test_zex_rld_rrd);
    
    return suite;
}