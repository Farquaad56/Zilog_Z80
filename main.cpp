// ============================================================================
// Programme principal — Tests ZEXALL/ZEXDOC pour émulateur Z80
// ============================================================================

#include <iostream>
#include "tests/zexall_tests.h"

// Déclarations des fonctions de test
ZexTestSuite* create_zexall_basic_tests();
ZexTestSuite* create_zexall_ld_tests();
ZexTestSuite* create_zexall_arith_tests();
ZexTestSuite* create_zexall_bitmanip_tests();
ZexTestSuite* create_zexall_jump_tests();
ZexTestSuite* create_zexall_cb_tests();
ZexTestSuite* create_zexall_ed_tests();
ZexTestSuite* create_zexall_dd_tests();
ZexTestSuite* create_zexall_fd_tests();

int main() {
    // Initialiser les variables globales du framework de test
    zex_tests_passed = 0;
    zex_tests_failed = 0;
    
    std::cout << "================================" << std::endl;
    std::cout << "  Émulateur Z80 — Tests ZEXALL complets" << std::endl;
    std::cout << "================================" << std::endl;
    
    // === Phase UNIQUE : ZEXALL (tous les opcodes) ===
    create_zexall_basic_tests()->run();
    create_zexall_ld_tests()->run();
    create_zexall_arith_tests()->run();
    create_zexall_bitmanip_tests()->run();
    create_zexall_jump_tests()->run();
    create_zexall_cb_tests()->run();
    create_zexall_ed_tests()->run();
    create_zexall_dd_tests()->run();
    create_zexall_fd_tests()->run();
    
    // Résumé final
    zex_print_summary();
    
    // Pause pour voir la sortie avant fermeture
    std::cout << "\nAppuyez sur Entree pour continuer..." << std::endl;
    std::cin.get();
    
    return (zex_tests_failed > 0) ? 1 : 0;
}
