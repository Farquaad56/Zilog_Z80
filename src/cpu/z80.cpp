#include "../include/cpu/z80.h"
#include <iostream>
#include "cpu/z80_ops.h"
#include "cpu/z80_cb.h"
#include "cpu/z80_ed.h"
#include "cpu/z80_dd.h"
#include "cpu/z80_fd.h"
#include "system/z80_bdos.h"

// ============================================================================
// Zilog Z80 CPU Emulator — Core Implementation
// ============================================================================
//
// Ce fichier implémente les fonctions de base du CPU Z80 :
//   - Initialisation (z80_init)
//   - Fetch mémoire (z80_fetch_byte, z80_fetch_word)
//   - Accès registres (z80_read_r, z80_write_r)
//   - Utilitaires flags (z80_parity, z80_set_flags_xy, z80_set_flags_8bit)
//   - ALU accumulateur (ADD/ADC/SUB/SBC/AND/OR/XOR/CP)
//   - INC / DEC 8-bit
//   - Opérations de pile (PUSH/POP)
//   - Interruptions INT/NMI
//   - Boucle Fetch-Decode-Execute principale (z80_step)
//
// Référence : Zilog Z80 CPU Complete User's Manual (1980)
// ============================================================================

// ============================================================================
// z80_init — Initialisation du CPU Z80 au reset matériel
// ============================================================================
// Réinitialise tous les registres et états internes aux valeurs qu'un Z80
// réel aurait après un cycle de reset matériel (RESET pin active).
//
// Valeurs post-reset conformes à la spécification Z80 :
//   - PC = 0x0000 (première instruction à l'adresse zéro)
//   - SP = 0xFFFF (pile pointe vers le sommet de la mémoire 64 Ko)
//   - Tous les autres registres = 0x0000
//   - IM = 0, IFF1 = IFF2 = false (interruptions désactivées)
//   - halted = false, ei_delay = false
//   - Callbacks mémoire/I/O = NULL (non définis)
// ============================================================================

void z80_init(Z80* cpu) {
    // ------------------------------------------------------------------------
    // Registres principaux — initialisés à 0x0000 post-reset
    // Le Z80 réel initialise AF, BC, DE, HL à 0 après un reset matériel.
    // ------------------------------------------------------------------------
    cpu->AF = 0x0000;   ///< Accumulateur A=0, Flags F=0 (tous effacés)
    cpu->BC = 0x0000;   ///< Registre pair B-C
    cpu->DE = 0x0000;   ///< Registre pair D-E
    cpu->HL = 0x0000;   ///< Pointeur mémoire H-L

    // ------------------------------------------------------------------------
    // Registres alternatifs (Shadow Registers) — initialisés à 0x0000
    // NOTE : Sur le Z80 réel, les registres alternatifs ne sont PAS
    // initialisés par le reset. Ils sont mis à 0 ici pour simplifier,
    // mais une implémentation plus précise laisserait leurs valeurs indéfinies.
    // ------------------------------------------------------------------------
    cpu->AF_ = 0x0000;   ///< Accumulateur alternatif A' + Flags F'
    cpu->BC_ = 0x0000;   ///< Registre pair B-C alternatif
    cpu->DE_ = 0x0000;   ///< Registre pair D-E alternatif
    cpu->HL_ = 0x0000;   ///< Pointeur mémoire alternatif

    // ------------------------------------------------------------------------
    // Registres d'index (IX, IY) — introduits par le Z80B, initialisés à 0
    // ------------------------------------------------------------------------
    cpu->IX = 0x0000;   ///< Registre d'index IX (substitue HL avec préfixe DD)
    cpu->IY = 0x0000;   ///< Registre d'index IY (substitue HL avec préfixe FD)

    // ------------------------------------------------------------------------
    // Compteur programme et Stack Pointer — valeurs post-reset du Z80 réel
    // PC=0x0000 : le BIOS commence à l'adresse zéro
    // SP=0xFFFF : la pile pointe vers le sommet de la mémoire 64 Ko
    // ------------------------------------------------------------------------
    cpu->PC = 0x0000;   ///< Program Counter — adresse de la prochaine instruction
    cpu->SP = 0xFFFF;   ///< Stack Pointer — sommet de la pile logique (64 Ko)

    // ------------------------------------------------------------------------
    // Registres spéciaux — I, R, WZ
    // I=0 : vecteur d'interruption IM2 à l'adresse 0x0000
    // R=0 : comptateur de rafraîchissement DRAM initialisé à zéro
    // ------------------------------------------------------------------------
    cpu->I = 0x00;      ///< Interrupt Vector Register (IM2) — adresse base = I × 256
    cpu->R = 0x00;      ///< Memory Refresh Counter — bits 0-6 utilisés pour DRAM refresh

    // Registre interne WZ (MEMPTR) — non accessible directement, utilisé en interne
    cpu->WZ = 0x0000;   ///< MEMPTR — registre caché pour adresses I/O et flags X/Y

    // ------------------------------------------------------------------------
    // État du contrôleur d'interruptions — post-reset
    // IFF1=false : interruptions INT désactivées après reset
    // IFF2=false : flip-flop sauvegardé également désactivé
    // IM=0 : mode d'interruption par défaut (mode table)
    // ------------------------------------------------------------------------
    cpu->IFF1 = false;   ///< Flip-flop interruption principale — INT désactivées post-reset
    cpu->IFF2 = false;   ///< Flip-flop sauvegardé — utilisé par RETI/RETN pour restaurer IFF1
    cpu->IM = 0;         ///< Interrupt Mode — 0=table, 1=vecteur fixe 0x38, 2=vecteur externe
    cpu->halted = false; ///< État HALT — CPU actif après reset

    // ------------------------------------------------------------------------
    // Callbacks mémoire/I/O — non définis par défaut
    // L'appelant DOIT définir ces callbacks avant d'exécuter z80_step().
    // Si NULL, un accès mémoire/I/O provoquera une erreur (segmentation).
    // ------------------------------------------------------------------------
    cpu->mem_read_fn = nullptr;     ///< Fonction de lecture mémoire (DOIT être défini)
    cpu->mem_write_fn = nullptr;    ///< Fonction d'écriture mémoire (DOIT être défini)
    cpu->io_read_fn = nullptr;      ///< Fonction de lecture port I/O (DOIT être défini)
    cpu->io_write_fn = nullptr;     ///< Fonction d'écriture port I/O (DOIT être défini)

    // ------------------------------------------------------------------------
    // Compteur de cycles cumulés — initialisé à zéro au démarrage
    // ------------------------------------------------------------------------
    cpu->total_cycles = 0;   ///< T-states totaux exécutés depuis le démarrage

    // ------------------------------------------------------------------------
    // Délai EI — initialisé à false (pas de délai au démarrage)
    // ------------------------------------------------------------------------
    cpu->ei_delay = false;   ///< Délai EI — interruptions bloquées après instruction EI
}

// ============================================================================
// Fetch mémoire — Lecture d'octets/mots depuis la mémoire via le PC
// ============================================================================

// ----------------------------------------------------------------------------
// z80_fetch_byte
// ----------------------------------------------------------------------------
// Lit un octet à l'adresse PC, incrémente PC de 1, et rafraîchit le registre R.
//
// Ce simulate les cycles de bus M1 (Machine Cycle 1) du Z80 réel :
//   1. L'octet à l'adresse PC est lu via mem_read_fn(PC)
//   2. Le PC est incrémenté pour pointer vers le prochain octet
//   3. Le registre R est rafraîchi : bit 0 basculé, bits 7-1 préservés
//      (le bit 7 de R est conservé car il indique que le refresh a été fait)
//   4. Le registre WZ est mis à jour avec la nouvelle valeur de PC
//
// @param cpu  Pointeur vers la structure Z80
// @return     Octet lu depuis l'adresse mémoire PC (little-endian)
// ----------------------------------------------------------------------------

uint8_t z80_fetch_byte(Z80* cpu) {
    // Lire l'octet à l'adresse PC via le callback mémoire défini par l'hôte
    uint8_t val = cpu->mem_read_fn(cpu->PC);

    // Incrémenter PC pour pointer vers l'octet suivant (comme le Z80 réel)
    cpu->PC++;

    // Rafraîchir le registre R (Memory Refresh Counter).
    // Sur le Z80 réel, le bit 7 de R est conservé (indique refresh fait),
    // et les bits 0-6 sont incrémentés modulo 128.
    cpu->R = (cpu->R & 0x80) | ((cpu->R + 1) & 0x7F);

    return val;
}

// ----------------------------------------------------------------------------
// z80_fetch_word
// ----------------------------------------------------------------------------
// Lit deux octets consécutifs depuis la mémoire (little-endian) et incrémente PC de 2.
//
// Le mot est construit en little-endian : premier octet lu = poids faible,
// second octet lu = poids fort. C'est le format natif du Z80 pour les mots 16-bit.
//
// @param cpu  Pointeur vers la structure Z80
// @return     Mot 16-bit lu depuis l'adresse PC (little-endian)
// ----------------------------------------------------------------------------

uint16_t z80_fetch_word(Z80* cpu) {
    // Premier octet = poids faible (little-endian)
    uint8_t lo = z80_fetch_byte(cpu);
    // Second octet = poids fort
    uint8_t hi = z80_fetch_byte(cpu);
    // Construire le mot 16-bit : HI<<8 | LO
    return static_cast<uint16_t>((hi << 8) | lo);
}

// ============================================================================
// Accès aux registres 8 bits — Décodage par index
// ============================================================================

// ----------------------------------------------------------------------------
// z80_read_r / z80_write_r
// ----------------------------------------------------------------------------
// Accèdent aux registres 8-bit du Z80 via un index de 0 à 7.
// L'index suit le format du champ z (3 bits) des instructions Z80 :
//   Index 0 → Registre B
//   Index 1 → Registre C
//   Index 2 → Registre D
//   Index 3 → Registre E
//   Index 4 → Registre H
//   Index 5 → Registre L
//   Index 6 → Mémoire [HL] (accès indirect via HL comme pointeur)
//   Index 7 → Registre A
//
// Pour l'index 6, un accès mémoire est effectué via mem_read_fn/mem_write_fn.
//
// @param cpu      Pointeur vers la structure Z80
// @param index    Index registre (0=B, 1=C, ..., 6=(HL), 7=A)
// @return         Valeur du registre ou de la mémoire [HL] (pour read_r)
// ----------------------------------------------------------------------------

uint8_t z80_read_r(Z80* cpu, int index) {
    switch (index) {
        case 0: return cpu->B;                    // Index 0 → Registre B
        case 1: return cpu->C;                    // Index 1 → Registre C
        case 2: return cpu->D;                    // Index 2 → Registre D
        case 3: return cpu->E;                    // Index 3 → Registre E
        case 4: return cpu->H;                    // Index 4 → Registre H
        case 5: return cpu->L;                    // Index 5 → Registre L
        case 6: return cpu->mem_read_fn(cpu->HL); // Index 6 → Mémoire [HL] (accès indirect)
        case 7: return cpu->A;                    // Index 7 → Registre A
        default: return 0;                        // Valeur par défaut pour index invalide
    }
}

void z80_write_r(Z80* cpu, int index, uint8_t value) {
    switch (index) {
        case 0: cpu->B = value; break;            // Index 0 → Registre B
        case 1: cpu->C = value; break;            // Index 1 → Registre C
        case 2: cpu->D = value; break;            // Index 2 → Registre D
        case 3: cpu->E = value; break;            // Index 3 → Registre E
        case 4: cpu->H = value; break;            // Index 4 → Registre H
        case 5: cpu->L = value; break;            // Index 5 → Registre L
        case 6: cpu->mem_write_fn(cpu->HL, value); break; // Index 6 → Mémoire [HL] (accès indirect)
        case 7: cpu->A = value; break;            // Index 7 → Registre A
        default: break;                           // Index invalide : aucune action
    }
}

// ============================================================================
// Fonctions utilitaires de flags — Calcul et positionnement des flags Z80
// ============================================================================

// ----------------------------------------------------------------------------
// z80_parity
// ----------------------------------------------------------------------------
// Calcule la parité paire d'une valeur 8-bit.
// Sur le Z80 réel, le flag PV est positionné selon la parité PAIRE :
//   - Parité paire (PV=1) : nombre pair de bits à 1 dans la valeur
//   - Impaire (PV=0) : nombre impair de bits à 1
//
// Algorithme optimisé : XOR en cascade des demi-mots + test du bit 0.
// Si le résultat du XOR en cascade est pair, la parité est paire.
//
// @param val  Valeur 8-bit à vérifier
// @return     true si parité PAIRE (nombre pair de bits à 1), false sinon
// ----------------------------------------------------------------------------

bool z80_parity(uint8_t val) {
    // XOR en cascade : combine tous les bits en un seul bit de parité
    val ^= val >> 4;   // Combine bits hauts et bas (demi-mots)
    val ^= val >> 2;   // Combine groupes de 2 bits
    val ^= val >> 1;   // Combine paires de bits
    return !(val & 1); // Si bit 0 = 0 → parité paire, sinon impaire
}

// ----------------------------------------------------------------------------
// z80_set_flags_xy
// ----------------------------------------------------------------------------
// Positionne les flags undocumented X et Y du registre F.
// Sur le Z80 réel, les bits 3 (X) et 5 (Y) du registre F sont copiés depuis
// les bits 3 et 5 du résultat de l'opération ALU. Ces flags ne sont jamais
// documentés par Zilog mais sont présents sur le silicium réel.
//
// Utilisés par : LDI, CPD, BIT b,(HL) (via WZ), et certaines instructions CB.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Valeur dont extraire les bits X (bit 3) et Y (bit 5)
// ----------------------------------------------------------------------------

void z80_set_flags_xy(Z80* cpu, uint8_t val) {
    // Effacer les flags X et Y existants
    cpu->F &= ~(FLAG_X | FLAG_Y);
    // Positionner X si bit 3 de val est à 1
    if (val & 0x08) cpu->F |= FLAG_X;
    // Positionner Y si bit 5 de val est à 1
    if (val & 0x20) cpu->F |= FLAG_Y;
}

// ----------------------------------------------------------------------------
// z80_set_flags_8bit
// ----------------------------------------------------------------------------
// Positionne les flags du registre F suite à une opération 8-bit.
// Cette fonction est utilisée par les instructions qui ne modifient pas le
// flag Carry (C) : INC, DEC, LD r,r', AND, OR, XOR.
//
// @param cpu          Pointeur vers la structure Z80
// @param result       Résultat 8-bit de l'opération
// @param is_add_sub   true pour ADD/SUB (N=1), false pour logique (N=0)
// @param is_add       true pour ADD/INC (H=0), false pour SUB/DEC (H=1 si borrow)
// @param carry_out    Retenue sortante du bit 7 → positionne C si true
// @param half_carry   Retenue semi-carry bits 3→4 → positionne H si true
// ----------------------------------------------------------------------------

void z80_set_flags_8bit(Z80* cpu, uint8_t result, bool is_add_sub, bool is_add, bool carry_out, bool half_carry) {
    // Effacer tous les flags sauf C (C est préservé par appelant)
    cpu->F = 0;

    // Flag Zero : positionné si le résultat est nul
    if (result == 0) cpu->F |= FLAG_Z;

    // Flag Sign : positionné si le bit 7 du résultat est à 1 (négatif en complément à deux)
    if (result & 0x80) cpu->F |= FLAG_S;

    // Flag Carry : positionné si une retenue sortante du bit 7 s'est produite
    if (carry_out) cpu->F |= FLAG_C;

    // Flag Half Carry : retenue semi-carry entre les bits 3 et 4
    if (half_carry) cpu->F |= FLAG_H;

    // Flag N : Add/Subtract — posé pour SUB/SBC/NEG, effacé pour AND/OR/XOR
    cpu->F |= is_add_sub ? FLAG_N : 0x00;

    // Flag Parity/Overflow : parité paire pour les opérations logiques
    if (!is_add_sub && z80_parity(result)) cpu->F |= FLAG_PV;

    // Flags X/Y : copiés depuis le résultat
    z80_set_flags_xy(cpu, result);
}

// ============================================================================
// Fonctions ALU — Unité Arithmétique et Logique (Accumulateur)
// ============================================================================
// Chaque fonction exécute une opération sur l'accumulateur A avec un opérande.
// Les flags S, Z, H, PV, N, C sont positionnés selon le comportement exact
// du silicium Z80 réel.

// ----------------------------------------------------------------------------
// z80_alu_add — ADD A,val (Addition 8-bit)
// ----------------------------------------------------------------------------
// Additionne val à l'accumulateur A et positionne les flags :
//   S = bit 7 du résultat, Z = (result==0), H = demi-carry bits 3→4,
//   C = carry sortant du bit 7, PV = overflow signé (débordement)
//
// L'overflow est détecté par la formule : ~(A ^ val) & (A ^ result) & 0x80
// Cela correspond à : signes identiques des opérandes ET signe différent du résultat.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit à ajouter à A
// ----------------------------------------------------------------------------

void z80_alu_add(Z80* cpu, uint8_t val) {
    // Calculer le résultat sur 16 bits pour détecter le carry sortant
    uint16_t result = static_cast<uint16_t>(cpu->A) + static_cast<uint16_t>(val);
    uint8_t res8 = static_cast<uint8_t>(result & 0xFF);

    // Détecter les retenues : carry du bit 7 et demi-carry bits 3→4
    bool carry_out = (result > 0xFF);
    bool half_carry = ((cpu->A & 0xF) + (val & 0xF)) > 0xF;

    // Détecter l'overflow signé : mêmes signes opérandes, signe différent résultat
    bool overflow = (~(static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(val)) &
                     (static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(res8))) & 0x80;

    // Positionner tous les flags
    cpu->F = 0;
    if (res8 == 0)   cpu->F |= FLAG_Z;     // Zero flag
    if (res8 & 0x80) cpu->F |= FLAG_S;     // Sign flag
    if (carry_out)   cpu->F |= FLAG_C;     // Carry flag
    if (half_carry)  cpu->F |= FLAG_H;     // Half carry flag
    if (overflow)    cpu->F |= FLAG_PV;    // Parity/Overflow flag

    z80_set_flags_xy(cpu, res8);           // Flags X/Y undocumented
    cpu->A = res8;                         // Stocker le résultat dans A
}

// ----------------------------------------------------------------------------
// z80_alu_adc — ADC A,val (Addition avec Carry)
// ----------------------------------------------------------------------------
// Additionne val ET le flag C à l'accumulateur A. Le carry existant est
// inclus dans le calcul, ce qui permet les additions multi-précision.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit à ajouter avec carry à A
// ----------------------------------------------------------------------------

void z80_alu_adc(Z80* cpu, uint8_t val) {
    // Récupérer le flag Carry existant (0 ou 1)
    uint8_t carry = TEST_FLAG(cpu, FLAG_C) ? 1 : 0;

    // Calculer A + val + C sur 16 bits pour détecter les retenues
    uint16_t result = static_cast<uint16_t>(cpu->A) + static_cast<uint16_t>(val) + static_cast<uint16_t>(carry);
    uint8_t res8 = static_cast<uint8_t>(result & 0xFF);

    // Détecter carry sortant, demi-carry et overflow signé
    bool carry_out = (result > 0xFF);
    bool half_carry = ((cpu->A & 0xF) + (val & 0xF) + carry) > 0xF;
    bool overflow = (~(static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(val)) &
                     (static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(res8))) & 0x80;

    // Positionner tous les flags
    cpu->F = 0;
    if (res8 == 0)   cpu->F |= FLAG_Z;
    if (res8 & 0x80) cpu->F |= FLAG_S;
    if (carry_out)   cpu->F |= FLAG_C;
    if (half_carry)  cpu->F |= FLAG_H;
    if (overflow)    cpu->F |= FLAG_PV;

    z80_set_flags_xy(cpu, res8);
    cpu->A = res8;
}

// ----------------------------------------------------------------------------
// z80_alu_sub — SUB val (Soustraction 8-bit)
// ----------------------------------------------------------------------------
// Soustrait val de l'accumulateur A et positionne les flags :
//   N=1 (flag Subtract toujours posé), S, Z, H, C, PV comme le Z80 réel.
//
// Le borrow (emprunt) est détecté en comparant A < val sur 16 bits signés.
// L'overflow signé : signes différents des opérandes ET signe différent du résultat.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit à soustraire de A
// ----------------------------------------------------------------------------

void z80_alu_sub(Z80* cpu, uint8_t val) {
    // Calculer A - val sur 16 bits signés pour détecter le borrow
    int16_t result = static_cast<int16_t>(cpu->A) - static_cast<int16_t>(val);
    uint8_t res8 = static_cast<uint8_t>(result & 0xFF);

    // Détecter le borrow (emprunt), demi-borrow bits 3→4 et overflow signé
    bool borrow_out = (static_cast<int16_t>(cpu->A) < val);
    bool half_borrow = ((cpu->A & 0xF) - (val & 0xF)) < 0;
    bool overflow = ((static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(val)) &
                     (static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(res8))) & 0x80;

    // Positionner tous les flags
    cpu->F = 0;
    if (res8 == 0)   cpu->F |= FLAG_Z;     // Zero flag
    if (res8 & 0x80) cpu->F |= FLAG_S;     // Sign flag
    if (borrow_out)  cpu->F |= FLAG_C;     // Carry = Borrow flag
    if (half_borrow) cpu->F |= FLAG_H;     // Half borrow flag
    if (overflow)    cpu->F |= FLAG_PV;    // Parity/Overflow flag

    cpu->F |= FLAG_N;                       // N=1 pour soustraction
    z80_set_flags_xy(cpu, res8);            // Flags X/Y undocumented
    cpu->A = res8;                          // Stocker le résultat dans A
}

// ----------------------------------------------------------------------------
// z80_alu_sbc — SBC A,val (Soustraction avec Borrow)
// ----------------------------------------------------------------------------
// Soustrait val ET le flag C de l'accumulateur A. Le borrow existant est
// inclus dans le calcul, ce qui permet les soustractions multi-précision.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit à soustraire avec borrow de A
// ----------------------------------------------------------------------------

void z80_alu_sbc(Z80* cpu, uint8_t val) {
    // Récupérer le flag Carry existant (utilisé comme borrow)
    uint8_t carry = TEST_FLAG(cpu, FLAG_C) ? 1 : 0;

    // Calculer A - val - C sur 16 bits signés pour détecter les emprunts
    int16_t result = static_cast<int16_t>(cpu->A) - static_cast<int16_t>(val) - static_cast<int16_t>(carry);
    uint8_t res8 = static_cast<uint8_t>(result & 0xFF);

    // Détecter borrow, demi-borrow et overflow signé
    bool borrow_out = (static_cast<int16_t>(cpu->A) < (val + carry));
    bool half_borrow = ((cpu->A & 0xF) - (val & 0xF) - carry) < 0;
    bool overflow = ((static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(val)) &
                     (static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(res8))) & 0x80;

    // Positionner tous les flags
    cpu->F = 0;
    if (res8 == 0)   cpu->F |= FLAG_Z;
    if (res8 & 0x80) cpu->F |= FLAG_S;
    if (borrow_out)  cpu->F |= FLAG_C;
    if (half_borrow) cpu->F |= FLAG_H;
    if (overflow)    cpu->F |= FLAG_PV;

    cpu->F |= FLAG_N;                       // N=1 pour soustraction avec borrow
    z80_set_flags_xy(cpu, res8);
    cpu->A = res8;
}

// ----------------------------------------------------------------------------
// z80_alu_and — AND val (ET logique)
// ----------------------------------------------------------------------------
// Effectue un ET logique bit à bit entre A et val. Flags :
//   H=1 (Half Carry toujours posé après AND sur le Z80 réel), N=0, C=0,
//   S, Z, PV selon le résultat, X/Y copiés depuis le résultat.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit pour l'opération ET logique avec A
// ----------------------------------------------------------------------------

void z80_alu_and(Z80* cpu, uint8_t val) {
    uint8_t result = cpu->A & val;

    // Positionner les flags selon le résultat de AND
    cpu->F = 0;
    if (result == 0)   cpu->F |= FLAG_Z;     // Zero flag
    if (result & 0x80) cpu->F |= FLAG_S;     // Sign flag
    cpu->F |= FLAG_H;                        // Half Carry TOUJOURS posé après AND
    if (z80_parity(result)) cpu->F |= FLAG_PV; // Parity flag

    z80_set_flags_xy(cpu, result);           // Flags X/Y undocumented
    cpu->A = result;                         // Stocker le résultat dans A
}

// ----------------------------------------------------------------------------
// z80_alu_or — OR val (OU logique)
// ----------------------------------------------------------------------------
// Effectue un OU logique bit à bit entre A et val. Flags :
//   H=0, N=0, C=0, S, Z, PV selon le résultat, X/Y copiés depuis le résultat.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit pour l'opération OU logique avec A
// ----------------------------------------------------------------------------

void z80_alu_or(Z80* cpu, uint8_t val) {
    uint8_t result = cpu->A | val;

    // Positionner les flags selon le résultat de OR
    cpu->F = 0;
    if (result == 0)   cpu->F |= FLAG_Z;     // Zero flag
    if (result & 0x80) cpu->F |= FLAG_S;     // Sign flag
    if (z80_parity(result)) cpu->F |= FLAG_PV; // Parity flag

    z80_set_flags_xy(cpu, result);           // Flags X/Y undocumented
    cpu->A = result;                         // Stocker le résultat dans A
}

// ----------------------------------------------------------------------------
// z80_alu_xor — XOR val (OU exclusif)
// ----------------------------------------------------------------------------
// Effectue un OU exclusif bit à bit entre A et val. Flags :
//   H=0, N=0, C=0, S, Z, PV selon le résultat, X/Y copiés depuis le résultat.
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit pour l'opération XOR avec A
// ----------------------------------------------------------------------------

void z80_alu_xor(Z80* cpu, uint8_t val) {
    uint8_t result = cpu->A ^ val;

    // Positionner les flags selon le résultat de XOR
    cpu->F = 0;
    if (result == 0)   cpu->F |= FLAG_Z;     // Zero flag — XOR A,A → Z=1
    if (result & 0x80) cpu->F |= FLAG_S;     // Sign flag
    if (z80_parity(result)) cpu->F |= FLAG_PV; // Parity flag

    z80_set_flags_xy(cpu, result);           // Flags X/Y undocumented
    cpu->A = result;                         // Stocker le résultat dans A
}

// ----------------------------------------------------------------------------
// z80_alu_cp — CP val (Compare)
// ----------------------------------------------------------------------------
// Compare A avec val en effectuant A - val sans stocker le résultat.
// Les flags sont positionnés exactement comme SUB val, mais A n'est pas modifié.
//
// Correction undocumented : les flags X/Y sont copiés depuis l'OPÉRANDE (val),
// pas depuis le résultat de la soustraction. C'est le comportement exact du
// silicium Z80 réel, documenté par Sean Young dans "Z80 Undocumented Instructions".
//
// @param cpu  Pointeur vers la structure Z80
// @param val  Opérande 8-bit à comparer avec A (A - val sans résultat)
// ----------------------------------------------------------------------------

void z80_alu_cp(Z80* cpu, uint8_t val) {
    // Calculer A - val sur 16 bits signés pour détecter les borrow/overflow
    int16_t result   = static_cast<int16_t>(cpu->A) - static_cast<int16_t>(val);
    uint8_t res8     = static_cast<uint8_t>(result & 0xFF);

    // Détecter le borrow, demi-borrow et overflow signé
    bool borrow_out  = (static_cast<int16_t>(cpu->A) < val);
    bool half_borrow = ((cpu->A & 0xF) - (val & 0xF)) < 0;
    // Overflow signé : signes différents des opérandes ET signe différent du résultat
    bool overflow    = ((static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(val)) &
                        (static_cast<int8_t>(cpu->A) ^ static_cast<int8_t>(res8))) & 0x80;

    // Positionner les flags exactement comme SUB
    cpu->F = 0;
    if (res8 == 0)   cpu->F |= FLAG_Z;     // Zero flag — A == val
    if (res8 & 0x80) cpu->F |= FLAG_S;     // Sign flag
    if (borrow_out)  cpu->F |= FLAG_C;     // Carry = Borrow flag
    if (half_borrow) cpu->F |= FLAG_H;     // Half borrow flag
    if (overflow)    cpu->F |= FLAG_PV;    // Parity/Overflow flag
    cpu->F |= FLAG_N;                       // N=1 pour comparaison

    // Flags X/Y depuis l'OPÉRANDE (val), pas le résultat — comportement réel Z80
    z80_set_flags_xy(cpu, val);
}

// ============================================================================
// INC / DEC — Incrémenter/Décrémenter registre 8-bit
// ============================================================================

// ----------------------------------------------------------------------------
// z80_inc_r — INC r (Incrémenter registre 8-bit)
// ----------------------------------------------------------------------------
// Incrémente le registre 8-bit par index et positionne les flags :
//   N=0, Z=(result==0), S=(bit7=1), H=(demi-carry bits 3→4),
//   PV=(val==0x7F → overflow signé 127→128), X/Y copiés depuis result.
// Le flag Carry (C) est préservé — INC ne modifie pas C.
//
// @param cpu     Pointeur vers la structure Z80
// @param index   Index registre (0=B, 1=C, ..., 6=(HL), 7=A)
// ----------------------------------------------------------------------------

void z80_inc_r(Z80* cpu, int index) {
    uint8_t val    = z80_read_r(cpu, index);       // Lire la valeur actuelle du registre
    uint8_t result = static_cast<uint8_t>(val + 1); // Incrémenter

    // Détecter le demi-carry (débordement du nibble bas : 0xF → 0x0)
    bool half_carry = (val & 0xF) == 0xF;

    // Préserver UNIQUEMENT le flag Carry, effacer les autres
    cpu->F &= FLAG_C;

    if (result == 0)    cpu->F |= FLAG_Z;         // Zero : wrap-around 0xFF → 0x00
    if (result & 0x80)  cpu->F |= FLAG_S;         // Sign : résultat négatif
    if (half_carry)     cpu->F |= FLAG_H;         // Half carry : nibble bas débordé
    if (val == 0x7F)    cpu->F |= FLAG_PV;        // Overflow : 127 → -128 (signé)

    z80_set_flags_xy(cpu, result);                // Flags X/Y undocumented
    z80_write_r(cpu, index, result);              // Écrire le résultat dans le registre
}

// ----------------------------------------------------------------------------
// z80_dec_r — DEC r (Décrémenter registre 8-bit)
// ----------------------------------------------------------------------------
// Décrémente le registre 8-bit par index et positionne les flags :
//   N=1, Z=(result==0), S=(bit7=1), H=(demi-borrow bits 3→4),
//   PV=(val==0x80 → overflow signé -128→127), X/Y copiés depuis result.
// Le flag Carry (C) est préservé — DEC ne modifie pas C.
//
// @param cpu     Pointeur vers la structure Z80
// @param index   Index registre (0=B, 1=C, ..., 6=(HL), 7=A)
// ----------------------------------------------------------------------------

void z80_dec_r(Z80* cpu, int index) {
    uint8_t val    = z80_read_r(cpu, index);       // Lire la valeur actuelle du registre
    uint8_t result = static_cast<uint8_t>(val - 1); // Décrémenter

    // Détecter le demi-borrow (emprunt du nibble bas : 0x0 → 0xF)
    bool half_borrow = (val & 0xF) == 0x0;

    // Préserver UNIQUEMENT le flag Carry, effacer les autres
    cpu->F &= FLAG_C;

    if (result == 0)    cpu->F |= FLAG_Z;         // Zero : wrap-around 0x00 → 0xFF
    if (result & 0x80)  cpu->F |= FLAG_S;         // Sign : résultat négatif
    if (half_borrow)    cpu->F |= FLAG_H;         // Half borrow : nibble bas emprunté
    if (val == 0x80)    cpu->F |= FLAG_PV;        // Overflow : -128 → 127 (signé)

    cpu->F |= FLAG_N;                               // N=1 pour soustraction
    z80_set_flags_xy(cpu, result);                  // Flags X/Y undocumented
    z80_write_r(cpu, index, result);                // Écrire le résultat dans le registre
}

// ============================================================================
// Fonctions de pile — Opérations PUSH/POP conformes au Z80 réel
// ============================================================================
// Le Z80 utilise une pile descendante (SP diminue lors du PUSH).
// L'ordre d'écriture est : octet HAUT en premier, puis octet BAS.
// L'ordre de lecture est : octet BAS en premier, puis octet HAUT.

// ----------------------------------------------------------------------------
// z80_push_word — PUSH val (Empiler un mot 16-bit)
// ----------------------------------------------------------------------------
// Empile un mot 16-bit sur la pile du Z80. Conformément au comportement réel :
//   1. SP est décrémenté de 1, octet HAUT écrit à [SP]
//   2. SP est décrémenté de 1, octet BAS écrit à [SP]
// Résultat : SP diminue de 2, l'ordre mémoire est HAUT→BAS (big-endian sur la pile).
//
// @param cpu     Pointeur vers la structure Z80
// @param val     Valeur 16-bit à empiler sur la pile
// ----------------------------------------------------------------------------

void z80_push_word(Z80* cpu, uint16_t val) {
    // Le Z80 pousse l'octet HAUT en premier (--SP), puis le BAS (--SP)
    // Octet haut : bits 15-8 → écrit à SP-1
    cpu->mem_write_fn(--cpu->SP, static_cast<uint8_t>((val >> 8) & 0xFF));
    // Octet bas : bits 7-0 → écrit à SP-2 (après décrément de SP)
    cpu->mem_write_fn(--cpu->SP, static_cast<uint8_t>(val & 0xFF));
}

// ----------------------------------------------------------------------------
// z80_pop_word — POP (Dépiler un mot 16-bit)
// ----------------------------------------------------------------------------
// Dépile un mot 16-bit depuis la pile du Z80. Conformément au comportement réel :
//   1. Octet BAS lu à [SP]
//   2. Octet HAUT lu à [SP+1]
//   3. SP est incrémenté de 2
// Résultat : l'ordre mémoire (HAUT→BAS) est reconstruit en un mot little-endian.
//
// @param cpu     Pointeur vers la structure Z80
// @return        Mot 16-bit dépillé depuis la pile
// ----------------------------------------------------------------------------

uint16_t z80_pop_word(Z80* cpu) {
    // Octet bas : lu à SP (adresse courante du sommet de pile)
    uint8_t lo = cpu->mem_read_fn(cpu->SP);
    // Octet haut : lu à SP+1 (adresse juste au-dessus du sommet)
    uint8_t hi = cpu->mem_read_fn(cpu->SP + 1);

    // Incrémenter SP de 2 après le dépilement
    cpu->SP += 2;

    // Reconstruire le mot : HI<<8 | LO (little-endian)
    return static_cast<uint16_t>((hi << 8) | lo);
}

// ============================================================================
// Fonctions d'interruptions — INT et NMI
// ============================================================================

// ----------------------------------------------------------------------------
// z80_interrupt — Traitement d'une interruption INT
// ----------------------------------------------------------------------------
// Gère une interruption INT reçue par le CPU Z80. Le comportement dépend du
// mode d'interruption (IM 0, 1 ou 2) défini par l'instruction ED 46/56/5E.
//
// Étapes communes à tous les modes :
//   1. Si IFF1=false, l'interruption est ignorée (désactivée)
//   2. IFF1=false (interruptions désactivées après acceptation)
//   3. IFF2 préservé (utilisé par RETI/RETN pour restaurer IFF1)
//   4. Sortie de HALT si le CPU est en pause
//   5. PC empilé sur la pile (sauvegarde du retour)
//   6. Saut selon le mode IM :
//       IM 0 : exécuter l'opcode sur le bus de données (vecteur périphérique)
//       IM 1 : appel fixe à l'adresse 0x0038 (vecteur RST 38h)
//       IM 2 : appel indirect via la table des vecteurs à l'adresse I×256+data_bus&0xFE
//
// @param cpu        Pointeur vers la structure Z80
// @param data_bus   Valeur sur le bus de données (utilisée en IM 2 pour calculer l'adresse du vecteur)
// ----------------------------------------------------------------------------

void z80_interrupt(Z80* cpu, uint8_t data_bus) {
    // Si les interruptions sont désactivées (IFF1=false), ignorer l'interruption
    if (!cpu->IFF1) return;

    // Désactiver IFF1 après acceptation de l'interruption
    // IFF2 est PRÉSERVÉ — il sera utilisé par RETI/RETN pour restaurer IFF1
    cpu->IFF1 = false;

    // Sortir de HALT si le CPU est en état d'attente (le réveiller)
    cpu->halted = false;

    // Sauvegarder le PC sur la pile avant le saut (comme un CALL)
    z80_push_word(cpu, cpu->PC);

    // Exécuter l'interruption selon le mode IM défini
    switch (cpu->IM) {
        case 0:
            // IM 0 : Mode table — le périphérique contrôle le bus et place un opcode.
            // Le Z80 exécute cet opcode. Par défaut, la plupart des systèmes IM 0
            // utilisent RST 38h (opcode 0xFF). Ici on fait un fallback sur 0x0038.
            cpu->PC = 0x0038;
            break;

        case 1:
            // IM 1 : Mode vecteur fixe — appel automatique à l'adresse 0x0038 (RST 38h).
            // C'est le mode le plus simple et le plus courant sur les systèmes ZX Spectrum.
            cpu->PC = 0x0038;
            break;

        case 2: {
            // IM 2 : Mode vecteur externe — adresse calculée à partir de I, PC et data_bus.
            // Le Z80 forme une adresse 16-bit : (I << 8) | (data_bus & 0xFE).
            // L'adresse + 1 donne l'octet haut du vecteur, l'adresse donne le bas.
            // Le & 0xFE aligne sur un mot car le Z80 ignore le bit 0 de l'adresse IM2.
            uint8_t aligned_data = data_bus & 0xFE;
            uint16_t vec_addr = (static_cast<uint16_t>(cpu->I) << 8) | static_cast<uint16_t>(aligned_data);

            // Lire le vecteur de adresse depuis la mémoire (comme un POP)
            uint8_t lo = cpu->mem_read_fn(vec_addr);       // Octet bas du vecteur
            uint8_t hi = cpu->mem_read_fn(vec_addr + 1);   // Octet haut du vecteur

            // Sauter vers l'adresse du gestionnaire d'interruption
            cpu->PC = static_cast<uint16_t>((hi << 8) | lo);
            break;
        }
    }

    // Rafraîchir le registre R pour les cycles supplémentaires de l'interruption
    cpu->R = (cpu->R & 0x80) | ((cpu->R + 2) & 0x7F);
}

// ----------------------------------------------------------------------------
// z80_nmi — Non-Maskable Interrupt (Interruption Non Masquable)
// ----------------------------------------------------------------------------
// Gère un NMI reçu par le CPU Z80. Le NMI est une interruption qui ne peut
// PAS être désactivée par DI — elle est toujours traitée.
//
// Comportement du Z80 réel :
//   1. IFF2 = IFF1 (sauvegarde de l'état des interruptions)
//   2. IFF1 = false (désactiver les interruptions après NMI)
//   3. PC empilé sur la pile
//   4. Saut fixe à l'adresse 0x0066 (vecteur NMI)
//   5. WZ = 0x0066
//
// Le vecteur NMI est fixe à 0x0066 — contrairement aux INT qui varient selon IM.
//
// @param cpu  Pointeur vers la structure Z80
// ----------------------------------------------------------------------------

void z80_nmi(Z80* cpu) {
    // Sortir de HALT si le CPU est en état d'attente
    cpu->halted = false;

    // Sauvegarder IFF1 dans IFF2 (utilisé par RETN pour restaurer IFF1)
    cpu->IFF2 = cpu->IFF1;
    // Désactiver les interruptions après NMI
    cpu->IFF1 = false;

    // Sauvegarder le PC sur la pile avant le saut NMI
    z80_push_word(cpu, cpu->PC);

    // Saut fixe vers le vecteur NMI à l'adresse 0x0066
    cpu->PC = 0x0066;
    cpu->WZ = 0x0066;   // Mettre à jour WZ (MEMPTR) pour les flags X/Y

    // Rafraîchir le registre R pour les cycles supplémentaires du NMI
    cpu->R = (cpu->R & 0x80) | ((cpu->R + 2) & 0x7F);
}

// ============================================================================
// Boucle principale Fetch-Decode-Execute — Cœur de l'émulateur Z80
// ============================================================================

// ----------------------------------------------------------------------------
// z80_step — Exécuter une instruction Z80
// ----------------------------------------------------------------------------
// Cette fonction est le cœur de l'émulateur. Elle exécute une seule instruction
// Z80 en trois phases : Fetch, Decode, Execute.
//
// Phase 1 — FETCH :
//   L'opcode est lu depuis la mémoire à l'adresse PC via mem_read_fn(PC).
//   Le PC est incrémenté et le registre R est rafraîchi.
//
// Phase 2 — DECODE :
//   L'opcode est décodé par un switch/case qui dispatche vers le bon handler :
//     - Opcode 0xCB → z80_exec_cb() (préfixe CB)
//     - Opcode 0xDD → z80_exec_dd() (préfixe DD/IX)
//     - Opcode 0xED → z80_exec_ed() (préfixe ED)
//     - Opcode 0xFD → z80_exec_fd() (préfixe FD/IY)
//     - Autres      → z80_exec_main() (instructions principales sans préfixe)
//
// Phase 3 — EXECUTE :
//   Le handler exécute l'instruction et retourne le nombre de T-states
//   (cycles machine) consommés. Ce nombre est ajouté au compteur total.
//
// Gestion spéciale :
//   - HALT : si cpu->halted=true, retourne 4 T-states (NOP) sans exécution
//   - EI delay : si cpu->ei_delay=true, les interruptions sont bloquées
//     pendant cette instruction et IFF1 est restauré depuis IFF2 après.
//
// @param cpu  Pointeur vers la structure Z80
// @return     Nombre de T-states (cycles machine) consommés par l'instruction
//             Retourne 4 si HALT est actif, 0 en cas d'erreur fatale
// ----------------------------------------------------------------------------

int z80_step(Z80* cpu) {
    // Si le CPU est en état HALT, exécuter un NOP et attendre une interruption
    if (cpu->halted) {
        // Rafraîchir R même en HALT (le Z80 réel continue le refresh DRAM)
        cpu->R = (cpu->R & 0x80) | ((cpu->R + 1) & 0x7F);
        return 4;  // 4 T-states pour HALT (cycle machine NOP)
    }

    // Gestion du délai EI (Enable Interrupts).
    // Sur le Z80 réel, l'instruction EI autorise les interruptions seulement
    // pendant l'instruction SUIVANTE. ei_delay=true bloque INT/NMI pendant
    // cette instruction et restaure IFF1 depuis IFF2 après exécution.
    if (cpu->ei_delay) {
        cpu->ei_delay = false;  // Clear le délai après cette instruction
        // Restaurer IFF1 depuis IFF2 pour permettre les interruptions APRÈS cette instruction
        cpu->IFF1 = cpu->IFF2;
    }

    // ===== PHASE 1 — FETCH =====
    // Lire l'opcode depuis la mémoire à l'adresse PC (incrémente PC et rafraîchit R)
    uint8_t opcode = z80_fetch_byte(cpu);

    // ===== PHASE 2 & 3 — DECODE & EXECUTE =====
    int cycles = 0;

    // Dispatcher : choisir le handler selon l'opcode (ou préfixe)
    switch (opcode) {
        case 0xCB: cycles = z80_exec_cb(cpu); break;   // Préfixe CB → Rotations, BIT, RES, SET
        case 0xDD: cycles = z80_exec_dd(cpu); break;   // Préfixe DD → Registre IX (index)
        case 0xED: cycles = z80_exec_ed(cpu); break;   // Préfixe ED → Instructions spécialisées
        case 0xFD: cycles = z80_exec_fd(cpu); break;   // Préfixe FD → Registre IY (index)
        default:   cycles = z80_exec_main(cpu, opcode); break;  // Instructions principales
    }

    return cycles;  // Retourner le nombre de T-states consommés
}