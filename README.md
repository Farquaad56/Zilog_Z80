# Zilog Z80 CPU Emulator

Émulateur précis du processeur **Zilog Z80** en C++20, implémentant l'intégralité de l'ensemble d'instructions documenté et undocumented du silicium réel.

---

## 📋 Table des matières

- [Architecture](#architecture)
- [Instructions émulées](#instructions-émulées)
- [Registres](#registres)
- [Flags](#flags)
- [Interruptions](#interruptions)
- [Utilisation de la bibliothèque](#utilisation-de-la-bibliothèque)
- [Tests et validation](#tests-et-validation)
- [Références](#références)

---

## 🏗️ Architecture

### Structure du projet

```
Emulator_CPU_Z80/
├── CMakeLists.txt              # Configuration de compilation (C++20, CMake 3.10+)
├── main.cpp                    # Programme principal — exécution des tests ZEXALL/ZEXDOC
├── README.md                   # Ce fichier
│
├── include/
│   └── cpu/
│       ├── z80.h               # Structure Z80 + API publique (flags, ALU, pile, INT)
│       ├── z80_ops.h           # Instructions principales sans préfixe (~128 opcodes)
│       ├── z80_cb.h            # Préfixe CB — Rotations, BIT, RES, SET
│       ├── z80_ed.h            # Préfixe ED — Instructions spécialisées (ADC/SBC HL, Block I/O)
│       └── z80_dd.h            # Préfixes DD/FD — Registres d'index IX/IY + dispatcher XY-CB
│
├── src/
│   ├── cpu/
│   │   ├── z80.cpp             # Initialisation, fetch mémoire, ALU, pile, INT/NMI, boucle principale
│   │   ├── z80_ops.cpp         # Décodeur principal — toutes les instructions sans préfixe
│   │   ├── z80_cb.cpp          # Préfixe CB — Rotations (RLC/RRC/RL/RR/SLA/SRA/SLL/SRL), BIT, RES, SET
│   │   ├── z80_ed.cpp          # Préfixe ED — ADC/SBC HL, Block Transfer, Block I/O, RLD/RRD, NEG...
│   │   ├── z80_dd.cpp          # Préfixe DD (IX) — Accès mémoire indexé avec déplacement signé
│   │   ├── z80_fd.cpp          # Préfixe FD (IY) — Accès mémoire indexé avec déplacement signé
│   │   └── z80_ddcb.cpp        # Dispatcher XY-CB (DD CB / FD CB) — Rotations/BIT/RES/SET sur (IX/IY+d)
│   └── system/
│       ├── memory.cpp          # Gestion de la mémoire 64 Ko (lecture/écriture)
│       └── z80_bdos.cpp        # Interface BDOS (CP/M) — appels système I/O
│
└── tests/                      # Suite de tests ZEXALL/ZEXDOC pour validation du CPU
```

### Configuration de compilation

| Paramètre | Valeur |
|-----------|--------|
| Standard C++ | C++20 (`CMAKE_CXX_STANDARD 20`) |
| CMake minimum | 3.10 |
| Bibliothèque Z80 | `z80_lib` (7 fichiers source CPU + 2 fichiers système) |
| Executable principal | `Emulator_CPU_Z80` (programme de tests ZEXALL/ZEXDOC) |

---

## 📖 Instructions émulées

### 1. Instructions principales (sans préfixe) — ~128 opcodes

#### NOP et Rotations accumulateur

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x00` | `NOP` | No Operation — ne fait rien | 4 |
| `0x07` | `RLCA` | Rotate Accumulator Left — rotation circulaire gauche de A (C=bit7, S/Z/H/PV/X/Y effacés) | 4 |
| `0x0F` | `RRCA` | Rotate Accumulator Right — rotation circulaire droite de A (C=bit0, S/Z/H/PV/X/Y effacés) | 4 |

#### Sauts conditionnels et inconditionnels

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x18` | `JR d` | Jump relative inconditionnelle (PC += déplacement signé 8-bit) | 12 |
| `0x20` | `JR NZ,d` | JR si Z=0 (Not Zero) | 12/7 |
| `0x28` | `JR Z,d` | JR si Z=1 (Zero) | 12/7 |
| `0x30` | `JR NC,d` | JR si C=0 (No Carry) | 12/7 |
| `0x38` | `JR C,d` | JR si C=1 (Carry) | 12/7 |
| `0xC3` | `JP nn` | Jump inconditionnelle vers adresse 16-bit | 10 |
| `0xE9` | `JP (HL)` | Jump vers l'adresse contenue dans HL | 4 |
| `0xC2` | `JP NZ,nn` | JP si Z=0 | 10/7 |
| `0xCA` | `JP Z,nn` | JP si Z=1 | 10/7 |
| `0xD2` | `JP NC,nn` | JP si C=0 | 10/7 |
| `0xDA` | `JP C,nn` | JP si C=1 | 10/7 |
| `0xE2` | `JP PO,nn` | JP si PV=0 (Parity Odd) | 10/7 |
| `0xEA` | `JP PE,nn` | JP si PV=1 (Parity Even) | 10/7 |
| `0xF2` | `JP P,nn` | JP si S=0 (Positive) | 10/7 |
| `0xFA` | `JP M,nn` | JP si S=1 (Minus/Negative) | 10/7 |

#### Appels et retours de sous-routine

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xCD` | `CALL nn` | Call inconditionnel — PUSH PC + JP nn | 17 |
| `0xC4` | `CALL NZ,nn` | CALL si Z=0 | 17/10 |
| `0xCC` | `CALL Z,nn` | CALL si Z=1 | 17/10 |
| `0xD4` | `CALL NC,nn` | CALL si C=0 | 17/10 |
| `0xDC` | `CALL C,nn` | CALL si C=1 | 17/10 |
| `0xE4` | `CALL PO,nn` | CALL si PV=0 | 17/10 |
| `0xEC` | `CALL PE,nn` | CALL si PV=1 | 17/10 |
| `0xF4` | `CALL P,nn` | CALL si S=0 | 17/10 |
| `0xFC` | `CALL M,nn` | CALL si S=1 | 17/10 |
| `0xC9` | `RET` | Return inconditionnel — POP PC | 10 |
| `0xC0` | `RET NZ` | RET si Z=0 | 11/5 |
| `0xC8` | `RET Z` | RET si Z=1 | 11/5 |
| `0xD0` | `RET NC` | RET si C=0 | 11/5 |
| `0xD8` | `RET C` | RET si C=1 | 11/5 |
| `0xE0` | `RET PO` | RET si PV=0 | 11/5 |
| `0xE8` | `RET PE` | RET si PV=1 | 11/5 |
| `0xF0` | `RET P` | RET si S=0 | 11/5 |
| `0xF8` | `RET M` | RET si S=1 | 11/5 |

#### Vecteurs de Restart (RST)

| Opcode | Instruction | Adresse cible | T-states |
|--------|-------------|---------------|----------|
| `0xC7` | `RST $00` | RST vers adresse 0x0000 — PUSH PC + JP 0x0000 | 16 |
| `0xCF` | `RST $08` | RST vers adresse 0x0008 — PUSH PC + JP 0x0008 | 16 |
| `0xD7` | `RST $10` | RST vers adresse 0x0010 — PUSH PC + JP 0x0010 | 16 |
| `0xDF` | `RST $18` | RST vers adresse 0x0018 — PUSH PC + JP 0x0018 | 16 |
| `0xE7` | `RST $20` | RST vers adresse 0x0020 — PUSH PC + JP 0x0020 | 16 |
| `0xEF` | `RST $28` | RST vers adresse 0x0028 — PUSH PC + JP 0x0028 | 16 |
| `0xF7` | `RST $30` | RST vers adresse 0x0030 — PUSH PC + JP 0x0030 | 16 |
| `0xFF` | `RST $38` | RST vers adresse 0x0038 — PUSH PC + JP 0x0038 | 16 |

#### INC / DEC registres 8-bit

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x04` | `INC B` | Incrémenter B (N=0, H=(B==0x0F), PV=(B==0x7F)) | 4 |
| `0x05` | `DEC B` | Décrémenter B (N=1, H=(B==0x00), PV=(B==0x80)) | 4 |
| `0x0C` | `INC C` | Incrémenter C | 4 |
| `0x0D` | `DEC C` | Décrémenter C | 4 |
| `0x14` | `INC D` | Incrémenter D | 4 |
| `0x15` | `DEC D` | Décrémenter D | 4 |
| `0x1C` | `INC E` | Incrémenter E | 4 |
| `0x1D` | `DEC E` | Décrémenter E | 4 |
| `0x24` | `INC H` | Incrémenter H | 4 |
| `0x25` | `DEC H` | Décrémenter H | 4 |
| `0x2C` | `INC L` | Incrémenter L | 4 |
| `0x2D` | `DEC L` | Décrémenter L | 4 |
| `0x34` | `INC (HL)` | Incrémenter la valeur en mémoire [HL] | 12 |
| `0x35` | `DEC (HL)` | Décrémenter la valeur en mémoire [HL] | 12 |
| `0x3C` | `INC A` | Incrémenter A | 4 |
| `0x3D` | `DEC A` | Décrémenter A | 4 |

#### LD — Charger des valeurs (registres 8-bit)

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x06` | `LD B,n` | Charger octet immédiat dans B | 7 |
| `0x0E` | `LD C,n` | Charger octet immédiat dans C | 7 |
| `0x16` | `LD D,n` | Charger octet immédiat dans D | 7 |
| `0x1E` | `LD E,n` | Charger octet immédiat dans E | 7 |
| `0x26` | `LD H,n` | Charger octet immédiat dans H | 7 |
| `0x2E` | `LD L,n` | Charger octet immédiat dans L | 7 |
| `0x36` | `LD (HL),n` | Charger octet immédiat en mémoire [HL] | 10 |
| `0x3E` | `LD A,n` | Charger octet immédiat dans A | 7 |

#### LD — Transfert registre à registre (64 combinaisons)

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x40` | `LD B,B` | B ← B (NOP) | 4 |
| `0x41` | `LD B,C` | B ← C | 4 |
| `0x42` | `LD B,D` | B ← D | 4 |
| `0x43` | `LD B,E` | B ← E | 4 |
| `0x44` | `LD B,H` | B ← H | 4 |
| `0x45` | `LD B,L` | B ← L | 4 |
| `0x46` | `LD B,(HL)` | B ← [HL] (accès mémoire) | 7 |
| `0x47` | `LD B,A` | B ← A | 4 |
| `0x48` | `LD C,B` | C ← B | 4 |
| `0x49` | `LD C,C` | C ← C (NOP) | 4 |
| `0x4A` | `LD C,D` | C ← D | 4 |
| `0x4B` | `LD C,E` | C ← E | 4 |
| `0x4C` | `LD C,H` | C ← H | 4 |
| `0x4D` | `LD C,L` | C ← L | 4 |
| `0x4E` | `LD C,(HL)` | C ← [HL] (accès mémoire) | 7 |
| `0x4F` | `LD C,A` | C ← A | 4 |
| `0x50` | `LD D,B` | D ← B | 4 |
| `0x51` | `LD D,C` | D ← C | 4 |
| `0x52` | `LD D,D` | D ← D (NOP) | 4 |
| `0x53` | `LD D,E` | D ← E | 4 |
| `0x54` | `LD D,H` | D ← H | 4 |
| `0x55` | `LD D,L` | D ← L | 4 |
| `0x56` | `LD D,(HL)` | D ← [HL] (accès mémoire) | 7 |
| `0x57` | `LD D,A` | D ← A | 4 |
| `0x58` | `LD E,B` | E ← B | 4 |
| `0x59` | `LD E,C` | E ← C | 4 |
| `0x5A` | `LD E,D` | E ← D | 4 |
| `0x5B` | `LD E,E` | E ← E (NOP) | 4 |
| `0x5C` | `LD E,H` | E ← H | 4 |
| `0x5D` | `LD E,L` | E ← L | 4 |
| `0x5E` | `LD E,(HL)` | E ← [HL] (accès mémoire) | 7 |
| `0x5F` | `LD E,A` | E ← A | 4 |
| `0x60` | `LD H,B` | H ← B | 4 |
| `0x61` | `LD H,C` | H ← C | 4 |
| `0x62` | `LD H,D` | H ← D | 4 |
| `0x63` | `LD H,E` | H ← E | 4 |
| `0x64` | `LD H,H` | H ← H (NOP) | 4 |
| `0x65` | `LD H,L` | H ← L | 4 |
| `0x66` | `LD H,(HL)` | H ← [HL] (accès mémoire) | 7 |
| `0x67` | `LD H,A` | H ← A | 4 |
| `0x68` | `LD L,B` | L ← B | 4 |
| `0x69` | `LD L,C` | L ← C | 4 |
| `0x6A` | `LD L,D` | L ← D | 4 |
| `0x6B` | `LD L,E` | L ← E | 4 |
| `0x6C` | `LD L,H` | L ← H | 4 |
| `0x6D` | `LD L,L` | L ← L (NOP) | 4 |
| `0x6E` | `LD L,(HL)` | L ← [HL] (accès mémoire) | 7 |
| `0x6F` | `LD L,A` | L ← A | 4 |
| `0x70` | `LD (HL),B` | [HL] ← B (accès mémoire) | 7 |
| `0x71` | `LD (HL),C` | [HL] ← C (accès mémoire) | 7 |
| `0x72` | `LD (HL),D` | [HL] ← D (accès mémoire) | 7 |
| `0x73` | `LD (HL),E` | [HL] ← E (accès mémoire) | 7 |
| `0x74` | `LD (HL),H` | [HL] ← H (accès mémoire) | 7 |
| `0x75` | `LD (HL),L` | [HL] ← L (accès mémoire) | 7 |
| `0x76` | `HALT` | Mettre le CPU en pause (attente INT/NMI) | 4 |
| `0x77` | `LD (HL),A` | [HL] ← A (accès mémoire) | 7 |
| `0x78` | `LD A,B` | A ← B | 4 |
| `0x79` | `LD A,C` | A ← C | 4 |
| `0x7A` | `LD A,D` | A ← D | 4 |
| `0x7B` | `LD A,E` | A ← E | 4 |
| `0x7C` | `LD A,H` | A ← H | 4 |
| `0x7D` | `LD A,L` | A ← L | 4 |
| `0x7E` | `LD A,(HL)` | A ← [HL] (accès mémoire) | 7 |
| `0x7F` | `LD A,A` | A ← A (NOP) | 4 |

#### ALU — Opérations arithmétiques et logiques avec opérande immédiate

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xC6` | `ADD A,n` | Addition octet immédiat à A (flags: S,Z,H,PV,C) | 7 |
| `0xCE` | `ADC A,n` | Addition avec carry à A (A + n + C) | 7 |
| `0xD6` | `SUB n` | Soustraire octet immédiat de A (N=1, flags: S,Z,H,PV,C) | 7 |
| `0xDE` | `SBC A,n` | Soustraction avec borrow de A (A - n - C) | 7 |
| `0xE6` | `AND n` | ET logique avec octet immédiat (H=1, N=0, C=0) | 7 |
| `0xEE` | `XOR n` | OU exclusif avec octet immédiat (N=0, H=0, C=0) | 7 |
| `0xF6` | `OR n` | OU logique avec octet immédiat (N=0, H=0, C=0) | 7 |
| `0xFE` | `CP n` | Comparer A avec octet immédiat (A - n sans résultat) | 7 |

#### ALU — Opérations arithmétiques et logiques registre à registre (80-BF)

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x80` | `ADD A,B` | Addition B à A | 4 |
| `0x81` | `ADD A,C` | Addition C à A | 4 |
| `0x82` | `ADD A,D` | Addition D à A | 4 |
| `0x83` | `ADD A,E` | Addition E à A | 4 |
| `0x84` | `ADD A,H` | Addition H à A | 4 |
| `0x85` | `ADD A,L` | Addition L à A | 4 |
| `0x86` | `ADD A,(HL)` | Addition [HL] à A (accès mémoire) | 7 |
| `0x87` | `ADD A,A` | Addition A à A = 2A | 4 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x88` | `ADC A,B` | Addition avec carry B à A (A + B + C) | 4 |
| `0x89` | `ADC A,C` | Addition avec carry C à A | 4 |
| `0x8A` | `ADC A,D` | Addition avec carry D à A | 4 |
| `0x8B` | `ADC A,E` | Addition avec carry E à A | 4 |
| `0x8C` | `ADC A,H` | Addition avec carry H à A | 4 |
| `0x8D` | `ADC A,L` | Addition avec carry L à A | 4 |
| `0x8E` | `ADC A,(HL)` | Addition avec carry [HL] à A (accès mémoire) | 7 |
| `0x8F` | `ADC A,A` | Addition avec carry A à A (A + A + C) | 4 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x90` | `SUB B` | Soustraire B de A (N=1) | 4 |
| `0x91` | `SUB C` | Soustraire C de A | 4 |
| `0x92` | `SUB D` | Soustraire D de A | 4 |
| `0x93` | `SUB E` | Soustraire E de A | 4 |
| `0x94` | `SUB H` | Soustraire H de A | 4 |
| `0x95` | `SUB L` | Soustraire L de A | 4 |
| `0x96` | `SUB (HL)` | Soustraire [HL] de A (accès mémoire) | 7 |
| `0x97` | `SUB A` | A - A = 0 | 4 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x98` | `SBC A,B` | Soustraction avec borrow B de A (A - B - C) | 4 |
| `0x99` | `SBC A,C` | Soustraction avec borrow C de A | 4 |
| `0x9A` | `SBC A,D` | Soustraction avec borrow D de A | 4 |
| `0x9B` | `SBC A,E` | Soustraction avec borrow E de A | 4 |
| `0x9C` | `SBC A,H` | Soustraction avec borrow H de A | 4 |
| `0x9D` | `SBC A,L` | Soustraction avec borrow L de A | 4 |
| `0x9E` | `SBC A,(HL)` | Soustraction avec borrow [HL] de A (accès mémoire) | 7 |
| `0x9F` | `SBC A,A` | A - C (A moins le carry) | 4 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xA0` | `AND B` | ET logique avec B (H=1, N=0, C=0) | 4 |
| `0xA1` | `AND C` | ET logique avec C | 4 |
| `0xA2` | `AND D` | ET logique avec D | 4 |
| `0xA3` | `AND E` | ET logique avec E | 4 |
| `0xA4` | `AND H` | ET logique avec H | 4 |
| `0xA5` | `AND L` | ET logique avec L | 4 |
| `0xA6` | `AND (HL)` | ET logique avec [HL] (accès mémoire) | 7 |
| `0xA7` | `AND A` | A AND A = A | 4 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xA8` | `XOR B` | OU exclusif avec B (N=0, H=0, C=0) | 4 |
| `0xA9` | `XOR C` | OU exclusif avec C | 4 |
| `0xAA` | `XOR D` | OU exclusif avec D | 4 |
| `0xAB` | `XOR E` | OU exclusif avec E | 4 |
| `0xAC` | `XOR H` | OU exclusif avec H | 4 |
| `0xAD` | `XOR L` | OU exclusif avec L | 4 |
| `0xAE` | `XOR (HL)` | OU exclusif avec [HL] (accès mémoire) | 7 |
| `0xAF` | `XOR A` | A XOR A = 0 | 4 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xB0` | `OR B` | OU logique avec B (N=0, H=0, C=0) | 4 |
| `0xB1` | `OR C` | OU logique avec C | 4 |
| `0xB2` | `OR D` | OU logique avec D | 4 |
| `0xB3` | `OR E` | OU logique avec E | 4 |
| `0xB4` | `OR H` | OU logique avec H | 4 |
| `0xB5` | `OR L` | OU logique avec L | 4 |
| `0xB6` | `OR (HL)` | OU logique avec [HL] (accès mémoire) | 7 |
| `0xB7` | `OR A` | A OR A = A | 4 |

#### CP — Comparer registre avec Accumulateur (B8-BF)

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xB8` | `CP B` | Comparer A avec B (A - B sans résultat, N=1) | 4 |
| `0xB9` | `CP C` | Comparer A avec C | 4 |
| `0xBA` | `CP D` | Comparer A avec D | 4 |
| `0xBB` | `CP E` | Comparer A avec E | 4 |
| `0xBC` | `CP H` | Comparer A avec H | 4 |
| `0xBD` | `CP L` | Comparer A avec L | 4 |
| `0xBE` | `CP (HL)` | Comparer A avec [HL] (accès mémoire) | 7 |
| `0xBF` | `CP A` | Comparer A avec A = 0 (Z=1, N=1) | 4 |

#### Instructions 16-bit — Chargement et manipulation de registres pairs

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x01` | `LD BC,nn` | Charger mot 16-bit dans BC (little-endian) | 10 |
| `0x11` | `LD DE,nn` | Charger mot 16-bit dans DE | 10 |
| `0x21` | `LD HL,nn` | Charger mot 16-bit dans HL | 10 |
| `0x31` | `LD SP,nn` | Charger mot 16-bit dans SP (Stack Pointer) | 10 |

#### ADD HL — Additionner un registre pair à HL

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x09` | `ADD HL,BC` | HL + BC → HL (flags: S,Z,H,PV,C) | 11 |
| `0x19` | `ADD HL,DE` | HL + DE → HL | 11 |
| `0x29` | `ADD HL,HL` | HL × 2 → HL (doublement) | 11 |
| `0x39` | `ADD HL,SP` | HL + SP → HL | 11 |

#### Transferts mémoire 16-bit

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x22` | `LD (nn),HL` | Stocker HL en adresse nn (octet bas puis haut) | 16 |
| `0x2A` | `LD HL,(nn)` | Charger HL depuis adresse nn (octet bas puis haut) | 16 |

#### INC/DEC registres 16-bit

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x03` | `INC BC` | Incrémenter BC de 1 | 6 |
| `0x0B` | `DEC BC` | Décrémenter BC de 1 | 6 |
| `0x13` | `INC DE` | Incrémenter DE de 1 | 6 |
| `0x1B` | `DEC DE` | Décrémenter DE de 1 | 6 |
| `0x23` | `INC HL` | Incrémenter HL de 1 | 6 |
| `0x2B` | `DEC HL` | Décrémenter HL de 1 | 6 |
| `0x33` | `INC SP` | Incrémenter SP de 1 | 6 |
| `0x3B` | `DEC SP` | Décrémenter SP de 1 | 6 |

#### Transferts A vers/depuis mémoire [BC] / [DE]

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x02` | `LD (BC),A` | Stocker A en mémoire [BC] | 7 |
| `0x0A` | `LD A,(BC)` | Charger A depuis mémoire [BC] | 7 |
| `0x12` | `LD (DE),A` | Stocker A en mémoire [DE] | 7 |
| `0x1A` | `LD A,(DE)` | Charger A depuis mémoire [DE] | 7 |

#### Transferts A vers/depuis mémoire adresse directe

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x32` | `LD (nn),A` | Stocker A en adresse nn | 13 |
| `0x3A` | `LD A,(nn)` | Charger A depuis adresse nn | 13 |

#### LD SP,HL — Charger SP depuis HL

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xF9` | `LD SP,HL` | SP ← HL (copie du pointeur de pile) | 6 |

#### PUSH / POP — Opérations de pile

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xC5` | `PUSH BC` | Empiler BC sur la pile (SP-=2, écrire haut puis bas) | 11 |
| `0xD5` | `PUSH DE` | Empiler DE sur la pile | 11 |
| `0xE5` | `PUSH HL` | Empiler HL sur la pile | 11 |
| `0xF5` | `PUSH AF` | Empiler AF (A + Flags) sur la pile | 11 |
| `0xC1` | `POP BC` | Dépiler vers BC (lire bas puis haut, SP+=2) | 10 |
| `0xD1` | `POP DE` | Dépiler vers DE | 10 |
| `0xE1` | `POP HL` | Dépiler vers HL | 10 |
| `0xF1` | `POP AF` | Dépiler vers AF (A + Flags restaurés) | 10 |

#### Instructions d'échange (EX)

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x08` | `EX AF,AF'` | Échanger AF avec les registres alternatifs AF' | 4 |
| `0xD9` | `EXX` | Échanger BC↔BC', DE↔DE', HL↔HL' (registres alternatifs) | 4 |
| `0xE3` | `EX (SP),HL` | Échanger HL avec le sommet de la pile (mot complet) | 19 |

#### Flags — Instructions spéciales modifiant les flags ou l'accumulateur

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x27` | `DAA` | Decimal Adjust Accumulator — ajustement BCD après ADD/ADC | 4 |
| `0x2F` | `CPL` | Complement Accumulator — inversion de tous les bits de A (H=1, N=1) | 4 |
| `0x37` | `SCF` | Set Carry Flag — C=1, effacer H et N | 4 |
| `0x3F` | `CCF` | Complement Carry Flag — inverser le flag C (C→H si C=1, C→1 si C=0) | 4 |

#### Interrupts — Enable / Disable

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0xF3` | `DI` | Disable Interrupts — IFF1=false, IFF2=false (désactiver les interruptions) | 4 |
| `0xFB` | `EI` | Enable Interrupts — IFF1=true avec délai d'une instruction (ei_delay) | 4 |

#### DJNZ — Decrement B, Jump if Not Zero

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `0x10` | `DJNZ d` | Décrémenter B, saut relatif si B≠0 (N=0) | 13/8 |

---

### 2. Préfixe CB — Rotations, BIT, RES, SET (~64 instructions)

#### Rotations/Décalages (x=0) — RLC, RRC, RL, RR, SLA, SRA, SLL, SRL

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `RLC B` | Rotate Left Circular — rotation circulaire gauche (bit7→bit0 et C) | 8 | — |
| `CB 0x` | `RLC C` | RLC sur registre C | 8 | — |
| `CB 0x` | `RLC D` | RLC sur registre D | 8 | — |
| `CB 0x` | `RLC E` | RLC sur registre E | 8 | — |
| `CB 0x` | `RLC H` | RLC sur registre H | 8 | — |
| `CB 0x` | `RLC L` | RLC sur registre L | 8 | — |
| `CB 06` | `RLC (HL)` | RLC sur mémoire [HL] | — | 15 |
| `CB 0x` | `RLC A` | RLC sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `RRC B` | Rotate Right Circular — rotation circulaire droite (bit0→bit7 et C) | 8 | — |
| `CB 0x` | `RRC C` | RRC sur registre C | 8 | — |
| `CB 0x` | `RRC D` | RRC sur registre D | 8 | — |
| `CB 0x` | `RRC E` | RRC sur registre E | 8 | — |
| `CB 0x` | `RRC H` | RRC sur registre H | 8 | — |
| `CB 0x` | `RRC L` | RRC sur registre L | 8 | — |
| `CB 06` | `RRC (HL)` | RRC sur mémoire [HL] | — | 15 |
| `CB 0x` | `RRC A` | RRC sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `RL B` | Rotate Left through Carry — rotation gauche via C (bit7→C, C→bit0) | 8 | — |
| `CB 0x` | `RL C` | RL sur registre C | 8 | — |
| `CB 0x` | `RL D` | RL sur registre D | 8 | — |
| `CB 0x` | `RL E` | RL sur registre E | 8 | — |
| `CB 0x` | `RL H` | RL sur registre H | 8 | — |
| `CB 0x` | `RL L` | RL sur registre L | 8 | — |
| `CB 06` | `RL (HL)` | RL sur mémoire [HL] | — | 15 |
| `CB 0x` | `RL A` | RL sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `RR B` | Rotate Right through Carry — rotation droite via C (bit0→C, C→bit7) | 8 | — |
| `CB 0x` | `RR C` | RR sur registre C | 8 | — |
| `CB 0x` | `RR D` | RR sur registre D | 8 | — |
| `CB 0x` | `RR E` | RR sur registre E | 8 | — |
| `CB 0x` | `RR H` | RR sur registre H | 8 | — |
| `CB 0x` | `RR L` | RR sur registre L | 8 | — |
| `CB 06` | `RR (HL)` | RR sur mémoire [HL] | — | 15 |
| `CB 0x` | `RR A` | RR sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `SLA B` | Shift Left Arithmetic — décalage arithmétique gauche (bit7→C, bit0=0) | 8 | — |
| `CB 0x` | `SLA C` | SLA sur registre C | 8 | — |
| `CB 0x` | `SLA D` | SLA sur registre D | 8 | — |
| `CB 0x` | `SLA E` | SLA sur registre E | 8 | — |
| `CB 0x` | `SLA H` | SLA sur registre H | 8 | — |
| `CB 0x` | `SLA L` | SLA sur registre L | 8 | — |
| `CB 06` | `SLA (HL)` | SLA sur mémoire [HL] | — | 15 |
| `CB 0x` | `SLA A` | SLA sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `SRA B` | Shift Right Arithmetic — décalage arithmétique droit (bit7 conservé, bit0→C) | 8 | — |
| `CB 0x` | `SRA C` | SRA sur registre C | 8 | — |
| `CB 0x` | `SRA D` | SRA sur registre D | 8 | — |
| `CB 0x` | `SRA E` | SRA sur registre E | 8 | — |
| `CB 0x` | `SRA H` | SRA sur registre H | 8 | — |
| `CB 0x` | `SRA L` | SRA sur registre L | 8 | — |
| `CB 06` | `SRA (HL)` | SRA sur mémoire [HL] | — | 15 |
| `CB 0x` | `SRA A` | SRA sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `SLL B` | Shift Left Logical undocumented — décalage logique gauche (bit7→C, bit0=1) | 8 | — |
| `CB 0x` | `SLL C` | SLL sur registre C | 8 | — |
| `CB 0x` | `SLL D` | SLL sur registre D | 8 | — |
| `CB 0x` | `SLL E` | SLL sur registre E | 8 | — |
| `CB 0x` | `SLL H` | SLL sur registre H | 8 | — |
| `CB 0x` | `SLL L` | SLL sur registre L | 8 | — |
| `CB 06` | `SLL (HL)` | SLL sur mémoire [HL] | — | 15 |
| `CB 0x` | `SLL A` | SLL sur registre A | 8 | — |

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `SRL B` | Shift Right Logical — décalage logique droit (bit7=0, bit0→C) | 8 | — |
| `CB 0x` | `SRL C` | SRL sur registre C | 8 | — |
| `CB 0x` | `SRL D` | SRL sur registre D | 8 | — |
| `CB 0x` | `SRL E` | SRL sur registre E | 8 | — |
| `CB 0x` | `SRL H` | SRL sur registre H | 8 | — |
| `CB 0x` | `SRL L` | SRL sur registre L | 8 | — |
| `CB 06` | `SRL (HL)` | SRL sur mémoire [HL] | — | 15 |
| `CB 0x` | `SRL A` | SRL sur registre A | 8 | — |

#### BIT b,r — Test de bit sans modifier le registre (x=1)

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `BIT 0,B` | Tester bit 0 de B (Z=1 si bit=0, H=1 toujours) | 8 | — |
| `CB 0x` | `BIT 0,C` | BIT 0 sur registre C | 8 | — |
| `CB 0x` | `BIT 0,D` | BIT 0 sur registre D | 8 | — |
| `CB 0x` | `BIT 0,E` | BIT 0 sur registre E | 8 | — |
| `CB 0x` | `BIT 0,H` | BIT 0 sur registre H | 8 | — |
| `CB 0x` | `BIT 0,L` | BIT 0 sur registre L | 8 | — |
| `CB 06` | `BIT 0,(HL)` | BIT 0 sur mémoire [HL] (X/Y depuis WZ>>8) | — | 12 |
| `CB 0x` | `BIT 0,A` | BIT 0 sur registre A | 8 | — |

*(Même structure pour les bits 1 à 7 : BIT 1,r, BIT 2,r, ..., BIT 7,r)*

#### RES b,r — Reset d'un bit (mettre le bit y à 0) (x=2)

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `RES 0,B` | Reset bit 0 de B (bit mis à 0, aucun flag modifié) | 8 | — |
| `CB 0x` | `RES 0,C` | RES 0 sur registre C | 8 | — |
| `CB 0x` | `RES 0,D` | RES 0 sur registre D | 8 | — |
| `CB 0x` | `RES 0,E` | RES 0 sur registre E | 8 | — |
| `CB 0x` | `RES 0,H` | RES 0 sur registre H | 8 | — |
| `CB 0x` | `RES 0,L` | RES 0 sur registre L | 8 | — |
| `CB 06` | `RES 0,(HL)` | RES 0 sur mémoire [HL] | — | 15 |
| `CB 0x` | `RES 0,A` | RES 0 sur registre A | 8 | — |

*(Même structure pour les bits 1 à 7 : RES 1,r, RES 2,r, ..., RES 7,r)*

#### SET b,r — Set d'un bit (mettre le bit y à 1) (x=3)

| Opcode pattern | Instruction | Description | T-states r≠(HL) | T-states r=(HL) |
|----------------|-------------|-------------|-----------------|-----------------|
| `CB 0x` | `SET 0,B` | Set bit 0 de B (bit mis à 1, aucun flag modifié) | 8 | — |
| `CB 0x` | `SET 0,C` | SET 0 sur registre C | 8 | — |
| `CB 0x` | `SET 0,D` | SET 0 sur registre D | 8 | — |
| `CB 0x` | `SET 0,E` | SET 0 sur registre E | 8 | — |
| `CB 0x` | `SET 0,H` | SET 0 sur registre H | 8 | — |
| `CB 0x` | `SET 0,L` | SET 0 sur registre L | 8 | — |
| `CB 06` | `SET 0,(HL)` | SET 0 sur mémoire [HL] | — | 15 |
| `CB 0x` | `SET 0,A` | SET 0 sur registre A | 8 | — |

*(Même structure pour les bits 1 à 7 : SET 1,r, SET 2,r, ..., SET 7,r)*

---

### 3. Préfixe ED — Instructions spécialisées (~64 instructions)

#### ADC HL / SBC HL — Opérations 16-bit sur le registre HL

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 4A` | `ADC HL,BC` | Addition avec carry BC à HL (HL + BC + C → HL) | 11 |
| `ED 5A` | `ADC HL,DE` | Addition avec carry DE à HL | 11 |
| `ED 6A` | `ADC HL,HL` | Addition avec carry HL à HL (HL × 2 + C) | 11 |
| `ED 7A` | `ADC HL,SP` | Addition avec carry SP à HL | 11 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 42` | `SBC HL,BC` | Soustraction avec borrow BC de HL (HL - BC - C → HL) | 11 |
| `ED 52` | `SBC HL,DE` | Soustraction avec borrow DE de HL | 11 |
| `ED 62` | `SBC HL,HL` | Soustraction avec borrow HL de HL (HL - C) | 11 |
| `ED 72` | `SBC HL,SP` | Soustraction avec borrow SP de HL | 11 |

#### Block Transfer — Transferts de blocs mémoire

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED B0` | `LDIR` | Block Transfer : copier [BC]→[HL], BC++, HL++, répéter jusqu'à BC=0 | 16 + 5×n |
| `ED B8` | `LDDR` | Block Transfer decrement : copier [BC]→[HL], BC--, HL--, répéter jusqu'à BC=0 | 16 + 5×n |
| `ED A0` | `CPIR` | Compare and Increment Repeat : comparer A avec [HL], HL++, répéter jusqu'à Z=1 ou BC=0 | 16 + 5×n |
| `ED A8` | `CPDR` | Compare and Decrement Repeat : comparer A avec [HL], HL--, répéter jusqu'à Z=1 ou BC=0 | 16 + 5×n |

#### Block I/O — Entrées/Sorties de blocs

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED A1` | `INIR` | Input Increment Repeat : lire port C→[HL], HL++, répéter jusqu'à BC=0 | 16 + 5×n |
| `ED A9` | `INDR` | Input Decrement Repeat : lire port C→[HL], HL--, répéter jusqu'à BC=0 | 16 + 5×n |
| `ED B1` | `OTIR` | Output Increment Repeat : écrire [HL]→port C, HL++, répéter jusqu'à BC=0 | 16 + 5×n |
| `ED B9` | `OTDR` | Output Decrement Repeat : écrire [HL]→port C, HL--, répéter jusqu'à BC=0 | 16 + 5×n |

#### Instructions I/O avec port C

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 78` | `IN B,(C)` | Lire octet depuis port C → B | 12 |
| `ED 79` | `IN C,(C)` | Lire octet depuis port C → C | 12 |
| `ED 7A` | `IN D,(C)` | Lire octet depuis port C → D | 12 |
| `ED 7B` | `IN E,(C)` | Lire octet depuis port C → E | 12 |
| `ED 7C` | `IN H,(C)` | Lire octet depuis port C → H | 12 |
| `ED 7D` | `IN L,(C)` | Lire octet depuis port C → L | 12 |
| `ED 7F` | `IN A,(C)` | Lire octet depuis port C → A | 12 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 78` | `OUT (C),B` | Écrire B vers port C | 12 |
| `ED 79` | `OUT (C),C` | Écrire C vers port C | 12 |
| `ED 7A` | `OUT (C),D` | Écrire D vers port C | 12 |
| `ED 7B` | `OUT (C),E` | Écrire E vers port C | 12 |
| `ED 7C` | `OUT (C),H` | Écrire H vers port C | 12 |
| `ED 7D` | `OUT (C),L` | Écrire L vers port C | 12 |
| `ED 7E` | `OUT (C),0` | Écrire 0 vers port C | 12 |
| `ED 7F` | `OUT (C),A` | Écrire A vers port C | 12 |

#### Registres spéciaux — I, R, A/I/R

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 47` | `LD I,A` | Copier A dans le registre I (Interrupt Vector Register) | 9 |
| `ED 57` | `LD R,A` | Copier A dans le registre R (Memory Refresh Counter) | 9 |
| `ED 4F` | `LD A,I` | Copier I dans A (A=I, flags S,Z,H,PV mis à jour, N=0, C=0) | 9 |
| `ED 5F` | `LD A,R` | Copier R dans A (A=R, flags S,Z,H,PV mis à jour, N=0, C=0) | 9 |

#### Interrupt Mode — Modes d'interruption

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 46` | `IM 0` | Interrupt Mode 0 — mode table (périphérique contrôle le bus) | 8 |
| `ED 56` | `IM 1` | Interrupt Mode 1 — vecteur fixe à l'adresse 0x0038 (RST 38h) | 8 |
| `ED 5E` | `IM 2` | Interrupt Mode 2 — vecteur externe via table I×256+data_bus&0xFE | 8 |

#### LD (nn),rp / LD rp,(nn) — Transferts mémoire 16-bit avec adresse directe

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 43` | `LD (nn),BC` | Stocker BC en adresse nn (octet bas puis haut) | 20 |
| `ED 53` | `LD (nn),DE` | Stocker DE en adresse nn | 20 |
| `ED 63` | `LD (nn),HL` | Stocker HL en adresse nn | 20 |
| `ED 73` | `LD (nn),SP` | Stocker SP en adresse nn | 20 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 4B` | `LD BC,(nn)` | Charger BC depuis adresse nn (octet bas puis haut) | 20 |
| `ED 5B` | `LD DE,(nn)` | Charger DE depuis adresse nn | 20 |
| `ED 6B` | `LD HL,(nn)` | Charger HL depuis adresse nn | 20 |
| `ED 7B` | `LD SP,(nn)` | Charger SP depuis adresse nn | 20 |

#### Instructions spéciales ED — NEG, RETI, RETN, RLD, RRD

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 44` | `NEG` | Negate Accumulator — A = 0 - A (soustraction avec borrow de zéro) | 8 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 45` | `RETI` | Return from Interrupt — restaurer IFF1 depuis IFF2, POP PC | 14 |
| `ED 5D` | `RETN` | Return from NMI — restaurer IFF1 depuis IFF2, POP PC (retour après NMI) | 14 |

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 67` | `RLD` | Rotate Left Decimal — rotation décimale : nibble bas de A ↔ nibble haut de [HL], nibble bas de [HL] → nibble bas de A | 18 |
| `ED 6F` | `RRD` | Rotate Right Decimal — rotation décimale inverse : nibble haut de A ↔ nibble bas de [HL], nibble haut de [HL] → nibble haut de A | 18 |

#### Sauts conditionnels ED

| Opcode | Instruction | Description | T-states |
|--------|-------------|-------------|----------|
| `ED 40` | `LD BC,nn` (ED) | Charger mot 16-bit dans BC (version ED alternative) | 10 |
| `ED 90` | `SBC A,n` (ED) | Soustraction avec borrow octet immédiat de A | 8 |

*(Note : Les sauts conditionnels via CALL/RET/JP sont principalement gérés par les opcodes principaux. Le préfixe ED ajoute des instructions complémentaires.)*

---

### 4. Préfixes DD / FD — Registres d'index IX / IY (~100+ instructions)

#### Instructions modifiées par le préfixe (HL remplacé par IX ou IY)

| Instruction | Description avec préfixe DD/IX | T-states typique |
|-------------|--------------------------------|------------------|
| `ADD IX,rp` / `ADD IY,rp` | Additioner un registre pair à IX/IY (flags: S,Z,H,PV,C) | 15 |
| `INC (IX+d)` / `INC (IY+d)` | Incrémenter la valeur en mémoire indexée [IX+d] ou [IY+d] | 23 |
| `DEC (IX+d)` / `DEC (IY+d)` | Décrémenter la valeur en mémoire indexée [IX+d] ou [IY+d] | 23 |
| `LD r,(IX+d)` / `LD r,(IY+d)` | Charger depuis mémoire indexée dans registre r | 19-20 |
| `LD (IX+d),r` / `LD (IY+d),r` | Stocker registre r en mémoire indexée [IX+d] ou [IY+d] | 19-20 |
| `LD IX,nn` / `LD IY,nn` | Charger mot 16-bit dans IX/IY | 14 |
| `INC IX` / `INC IY` | Incrémenter le registre d'index de 1 | 10 |
| `DEC IX` / `DEC IY` | Décrémenter le registre d'index de 1 | 10 |
| `PUSH IX` / `PUSH IY` | Empiler IX/IY sur la pile | 15 |
| `POP IX` / `POP IY` | Dépiler vers IX/IY | 14 |
| `EX (SP),IX` / `EX (SP),IY` | Échanger IX/IY avec le sommet de la pile | 23 |
| `LD SP,IX` / `LD SP,IY` | Charger SP depuis IX/IY | 8 |
| `JP (IX)` / `JP (IY)` | Saut vers l'adresse contenue dans IX/IY | 4 |

#### Accès mémoire indexé avec déplacement signé 8-bit

| Instruction | Description | T-states |
|-------------|-------------|----------|
| `(IX+d)` | Accès mémoire via IX + déplacement signé d (-128..+127) | 10-23 selon l'instruction |
| `(IY+d)` | Accès mémoire via IY + déplacement signé d (-128..+127) | 10-23 selon l'instruction |

#### Demi-registres IXH/IXL et IYH/IYL (undocumented)

| Instruction | Description | T-states |
|-------------|-------------|----------|
| `LD IXH,r` / `LD IYH,r` | Charger registre dans la moitié haute de IX/IY | 8 |
| `LD r,IXH` / `LD r,IYH` | Charger la moitié haute de IX/IY dans registre | 8 |
| `LD IXL,r` / `LD IYL,r` | Charger registre dans la moitié basse de IX/IY | 8 |
| `LD r,IXL` / `LD r,IYL` | Charger la moitié basse de IX/IY dans registre | 8 |

#### Opcodes undocumented avec préfixe DD/FD (0x80-0xBF)

| Opcode pattern | Instruction | Description | T-states |
|----------------|-------------|-------------|----------|
| `DD 80` / `FD 80` | `ADD IX,BC` / `ADD IY,BC` | Addition BC à IX/IY (undocumented opcode mapping) | 15 |
| `DD 86` / `FD 86` | `AND (IX+d)` / `AND (IY+d)` | ET logique avec mémoire indexée | 23 |
| `DD BF` / `FD BF` | `CP IXH` / `CP IYH` | Comparer A avec la moitié haute de IX/IY (undocumented) | 8 |

#### Préfixe XY-CB — Rotations/BIT/RES/SET sur mémoire indexée

| Instruction | Description | T-states |
|-------------|-------------|----------|
| `DD CB d RLC (IX+d)` | Rotation circulaire gauche de [IX+d] | 23 |
| `FD CB d RRC (IY+d)` | Rotation circulaire droite de [IY+d] | 23 |
| `DD CB d BIT b,(IX+d)` | Tester bit b de [IX+d] | 20 |
| `FD CB d RES b,(IY+d)` | Reset bit b de [IY+d] | 23 |
| `DD CB d SET b,(IX+d)` | Set bit b de [IX+d] | 23 |

---

## 📦 Registres

### Structure Z80 complète

| Champ | Type | Taille | Description | Valeur post-reset |
|-------|------|--------|-------------|-------------------|
| `AF` | union | 16-bit | Accumulateur A + Flags F | 0x0000 |
| `BC` | union | 16-bit | Registre pair B-C | 0x0000 |
| `DE` | union | 16-bit | Registre pair D-E | 0x0000 |
| `HL` | union | 16-bit | Pointeur mémoire H-L | 0x0000 |
| `AF_` | uint16_t | 16-bit | Accumulateur alternatif A' + Flags F' | 0x0000 (initialisé pour simplifier) |
| `BC_` | uint16_t | 16-bit | Registre pair B-C alternatif | 0x0000 |
| `DE_` | uint16_t | 16-bit | Registre pair D-E alternatif | 0x0000 |
| `HL_` | uint16_t | 16-bit | Pointeur mémoire alternatif | 0x0000 |
| `IX` | union | 16-bit | Registre d'index IX (substitue HL avec préfixe DD) | 0x0000 |
| `IY` | union | 16-bit | Registre d'index IY (substitue HL avec préfixe FD) | 0x0000 |
| `PC` | uint16_t | 16-bit | Program Counter — adresse de la prochaine instruction | 0x0000 |
| `SP` | uint16_t | 16-bit | Stack Pointer — sommet de la pile logique | 0xFFFF |
| `I` | uint8_t | 8-bit | Interrupt Vector Register (IM2) — adresse base = I × 256 | 0x00 |
| `R` | uint8_t | 8-bit | Memory Refresh Counter — bits 0-6 pour DRAM refresh | 0x00 |
| `WZ` | uint16_t | 16-bit | MEMPTR — registre caché pour adresses I/O et flags X/Y | 0x0000 |

### Registres individuels (accès 8-bit)

| Registre | Position dans union | Description |
|----------|---------------------|-------------|
| `A` | Byte haut de AF | Accumulateur principal — opérande ALU |
| `F` | Byte bas de AF | Registre des flags (S, Z, H, PV, N, C, X, Y) |
| `B` | Byte haut de BC | Registre 8-bit pair avec C |
| `C` | Byte bas de BC | Registre 8-bit pair avec B (aussi utilisé comme port I/O) |
| `D` | Byte haut de DE | Registre 8-bit pair avec E |
| `E` | Byte bas de DE | Registre 8-bit pair avec D |
| `H` | Byte haut de HL | Pointeur mémoire haut (pair avec L) |
| `L` | Byte bas de HL | Pointeur mémoire bas (pair avec H) |
| `IXH` | Byte haut de IX | Moitié haute du registre d'index IX (undocumented demi-registre) |
| `IXL` | Byte bas de IX | Moitié basse du registre d'index IX |
| `IYH` | Byte haut de IY | Moitié haute du registre d'index IY (undocumented demi-registre) |
| `IYL` | Byte bas de IY | Moitié basse du registre d'index IY |

---

## 🏁 Flags

### Registre F — Flags Register (8 bits)

| Bit | Flag | Nom | Description | Positionné par |
|-----|------|-----|-------------|----------------|
| 7 | `FLAG_S` | Sign | Bit 7 du résultat (négatif en complément à deux) | ADD, ADC, SUB, SBC, INC, DEC, AND, OR, XOR, CP, BIT |
| 6 | `FLAG_Z` | Zero | Le résultat de l'opération est nul | ADD, ADC, SUB, SBC, INC, DEC, AND, OR, XOR, CP, BIT |
| 5 | `FLAG_Y` | Undocumented bit 5 | Copié depuis le bit 5 du résultat (utilisé par LDI/CPD/BIT) | Toutes les opérations ALU |
| 4 | `FLAG_H` | Half Carry | Retenue semi-carry entre les bits 3 et 4 | ADD, ADC, SUB, SBC, INC, DEC, AND, DAA, BIT |
| 3 | `FLAG_X` | Undocumented bit 3 | Copié depuis le bit 3 du résultat (utilisé par LDI/CPD/BIT) | Toutes les opérations ALU |
| 2 | `FLAG_N` | Add/Subtract | Indique une opération SUB (posé par SUB/SBC/NEG, effacé par AND/OR/XOR) | SUB, SBC, NEG |
| 1 | `FLAG_PV` | Parity/Overflow | Parité paire ou débordement arithmétique signé | ADD, ADC, SUB, SBC, INC, DEC, OR, XOR, CP |
| 0 | `FLAG_C` | Carry | Retenue/carry sortant du bit 7 | ADD, ADC, SUB, SBC, RLC, RRC, RL, RR, SLA, SRA, SLL, SRL |

### Macros de flags (définies dans z80.h)

```cpp
#define FLAG_C  0x01   ///< Carry — Retenue/carry sortant du bit 7
#define FLAG_N  0x02   ///< Add/Subtract — Indique une opération SUB
#define FLAG_PV 0x04   ///< Parity/Overflow — Parité paire ou débordement arithmétique
#define FLAG_X  0x08   ///< Flag undocumented bit 3 (utilisé par LDI/CPD/BIT)
#define FLAG_H  0x10   ///< Half Carry — Retenue semi-carry entre les bits 3 et 4
#define FLAG_Y  0x20   ///< Flag undocumented bit 5 (utilisé par LDI/CPD/BIT)
#define FLAG_Z  0x40   ///< Zero — Le résultat de l'opération est nul
#define FLAG_S  0x80   ///< Sign — Bit 7 du résultat (négatif en complément à deux)

#define TEST_FLAG(cpu, f)  ((cpu)->F & (f))  // Teste si un flag est positionné
```

---

## 🔔 Interruptions

### Modes d'interruption (IM 0/1/2)

| Mode | Opcode de configuration | Description | Vecteur d'interruption | T-states |
|------|------------------------|-------------|------------------------|----------|
| IM 0 | `ED 46` | Mode table — le périphérique contrôle le bus et place un opcode | Déterminé par l'opcode du périphérique | 8 |
| IM 1 | `ED 56` | Mode vecteur fixe — appel automatique à l'adresse 0x0038 (RST 38h) | Adresse fixe 0x0038 | 8 |
| IM 2 | `ED 5E` | Mode vecteur externe — adresse calculée depuis I×256 + data_bus&0xFE | Table des vecteurs à l'adresse I×256+data_bus&0xFE | 8 |

### Gestion INT/NMI

| Fonction | Description |
|----------|-------------|
| `z80_interrupt(cpu, data_bus)` | Traitement d'une interruption INT selon le mode IM défini. Étapes : vérification IFF1, désactivation IFF1, sortie de HALT, PUSH PC, saut selon IM 0/1/2, rafraîchissement R |
| `z80_nmi(cpu)` | Traitement d'un NMI (Non-Maskable Interrupt) — toujours traité même si DI est actif. Étapes : IFF2=IFF1, IFF1=false, PUSH PC, saut vers 0x0066 |

### Flip-flops d'interruption

| Champ | Type | Description |
|-------|------|-------------|
| `IFF1` | bool | Flip-flop interruption principale — true = interruptions autorisées |
| `IFF2` | bool | Flip-flop sauvegardé — copie de IFF1 après CALL/JMP (utilisé par RETI/RETN pour restaurer IFF1) |
| `IM` | int | Mode d'interruption — 0=table, 1=vecteur fixe 0x38, 2=vecteur externe |
| `ei_delay` | bool | Délai EI — interruptions bloquées pendant l'instruction suivant EI |

---

## 🛠️ Utilisation de la bibliothèque

### Initialisation du CPU

```cpp
#include "cpu/z80.h"

Z80 cpu;
z80_init(&cpu);  // Initialise tous les registres aux valeurs post-reset
```

### Définir les callbacks mémoire et I/O

```cpp
// Lecture octet depuis adresse mémoire 16-bit
uint8_t my_mem_read(uint16_t addr) {
    return memory[addr];
}

// Écriture octet dans mémoire 16-bit
void my_mem_write(uint16_t addr, uint8_t value) {
    memory[addr] = value;
}

// Lecture octet depuis port I/O 16-bit
uint8_t my_io_read(uint16_t port) {
    return io_ports[port];
}

// Écriture octet vers port I/O 16-bit
void my_io_write(uint16_t port, uint8_t value) {
    io_ports[port] = value;
}

// Associer les callbacks au CPU
cpu.mem_read_fn = my_mem_read;
cpu.mem_write_fn = my_mem_write;
cpu.io_read_fn = my_io_read;
cpu.io_write_fn = my_io_write;
```

### Boucle d'exécution principale

```cpp
while (running) {
    int cycles = z80_step(&cpu);  // Exécute une instruction, retourne les T-states
    total_cycles += cycles;
}
```

---

## 🧪 Tests et validation

### Suite de tests ZEXALL/ZEXDOC

Le projet inclut une suite complète de tests pour valider le comportement du CPU :

| Fichier test | Couverture | Description |
|--------------|------------|-------------|
| `tests/zexall_basic.cpp` | Instructions de base | NOP, rotations accumulateur (RLCA/RRCA), HALT |
| `tests/zexall_ld.cpp` | Instructions LD | Tous les transferts de données (registres 8-bit et 16-bit) |
| `tests/zexall_arith.cpp` | Instructions ALU | ADD, ADC, SUB, SBC avec tous les opérandes |
| `tests/zexall_bitmanip.cpp` | Manipulation de bits | BIT, RES, SET avec préfixe CB |
| `tests/zexall_jumps.cpp` | Sauts conditionnels | JP, JR, CALL, RET avec toutes les conditions (NZ/Z/NC/C/PO/PE/P/M) |
| `tests/zexall_cb.cpp` | Préfixe CB complet | Rotations RLC/RRC/RL/RR/SLA/SRA/SLL/SRL sur tous les registres et mémoire |
| `tests/zexall_ed.cpp` | Préfixe ED complet | ADC/SBC HL, Block Transfer (LDIR/LDDR/CPIR/CPDR), Block I/O, RLD/RRD, NEG, RETI/RETN |
| `tests/zexall_dd.cpp` | Préfixe DD (IX) | Instructions avec registre IX et accès mémoire indexé |
| `tests/zexall_fd.cpp` | Préfixe FD (IY) | Instructions avec registre IY et accès mémoire indexé |
| `tests/zexall_zexdoc_stub.cpp` | Tests ZEXDOC | Instructions documentées du manuel officiel Zilog |

### Configuration de compilation CMake

```bash
mkdir build && cd build
cmake ..
make
./Emulator_CPU_Z80
```

---

## 📚 Références

| Référence | Description |
|-----------|-------------|
| [Zilog Z80 CPU Complete User's Manual (1980)](https://www.zilog.com/docs/z80/um0080.pdf) | Manuel officiel de référence du processeur Zilog Z80 |
| [Sean Young — Z80 Undocumented Instructions](http://www.zophar.net/os/z80undoc.html) | Documentation complète des instructions undocumented (SLL, demi-registres IXH/IXL/IYH/IYL, flags X/Y dans BIT CP, etc.) |
| [Z80 CPU Pin and Timing Diagrams](https://www.rjo.gov.bc.ca/~rjones/z80/timing.html) | Diagrammes de timing et cycles machine (T-states) pour chaque instruction |

---

## 📄 Licence

Ce projet est distribué dans le but de fournir une implémentation de référence précise du CPU Zilog Z80.