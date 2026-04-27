#include "../include/cpu/z80.h"
#include "system/z80_bdos.h"
#include <iostream>

// ============================================================================
// Handler BDOS pour emulation CP/M — Validation ZEXALL/ZEXDOC
// ============================================================================

static void (*g_print_char_fn)(char) = nullptr;
static const char* (*g_print_string_fn)(const char*) = nullptr;

void z80_bdos_init(void (*print_char)(char), const char* (*print_string)(const char*)) {
    g_print_char_fn = print_char;
    g_print_string_fn = print_string;
}

static void bdos_putchar(char c) {
    if (g_print_char_fn) {
        g_print_char_fn(c);
    } else {
        std::putchar(c);
    }
}

static void bdos_putstr(const char* str) {
    if (g_print_string_fn) {
        g_print_string_fn(str);
    } else {
        std::puts(str);
    }
}

bool z80_handle_bdos(Z80* cpu) {
    // Fonction 2 : Afficher un caractère en E
    if (cpu->C == 2) {
        bdos_putchar(static_cast<char>(cpu->E));
        return true;
    }
    
    // Fonction 9 : Afficher une chaîne terminée par '$' à l'adresse DE
    if (cpu->C == 9) {
        uint16_t addr = cpu->DE;
        while (true) {
            char c = static_cast<char>(cpu->mem_read_fn(addr));
            if (c == '$') break;
            bdos_putchar(c);
            addr++;
        }
        return true;
    }
    
    return false;
}

