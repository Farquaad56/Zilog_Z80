#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <iostream>
#include <iomanip>
#include <string>
#include <functional>
#include <vector>

// ============================================================================
// Framework de test minimal pour l'émulateur Z80
// ============================================================================

// Variables globales déclarées extern pour éviter les définitions multiples
extern int tests_passed;
extern int tests_failed;

// Initialisation globale (à appeler une seule fois au démarrage)
inline void test_init_globals() {
    tests_passed = 0;
    tests_failed = 0;
}

#define ASSERT_EQ(val, expected, msg) \
    do { \
        int __v = static_cast<int>(val); \
        int __e = static_cast<int>(expected); \
        if (__v != __e) { \
            std::cerr << "  [FAIL] " << msg << " : attendu " << __e \
                      << ", obtenu " << __v << " (0x" << std::hex << std::setw(2) << std::setfill('0') << __v << std::dec << ")" << std::endl; \
            tests_failed++; \
        } else { \
            tests_passed++; \
        } \
    } while(0)

#define ASSERT_TRUE(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "  [FAIL] " << msg << std::endl; \
            tests_failed++; \
        } else { \
            tests_passed++; \
        } \
    } while(0)

#define ASSERT_FALSE(cond, msg) \
    do { \
        if ((cond)) { \
            std::cerr << "  [FAIL] " << msg << std::endl; \
            tests_failed++; \
        } else { \
            tests_passed++; \
        } \
    } while(0)

#define ASSERT_BYTES_MATCH(actual, expected, len, msg) \
    do { \
        bool match = true; \
        for (int __i = 0; __i < (len); __i++) { \
            if ((actual)[__i] != (expected)[__i]) { \
                std::cerr << "  [FAIL] " << msg << " : octet[" << __i << "] attendu 0x" \
                          << std::hex << static_cast<int>((expected)[__i]) << ", obtenu 0x" \
                          << static_cast<int>((actual)[__i]) << std::dec << std::endl; \
                match = false; \
            } \
        } \
        if (match) tests_passed++; \
        else tests_failed++; \
    } while(0)

typedef std::function<void()> test_func;

class TestSuite {
public:
    std::string name;
    std::vector<test_func> tests;
    
    TestSuite(const std::string& n) : name(n) {}
    
    void add(test_func t) {
        tests.push_back(t);
    }
    
    void add_suite(TestSuite* suite) {
        if (suite) {
            for (auto& t : suite->tests) {
                tests.push_back(t);
            }
            delete suite;
        }
    }
    
    void run() {
        std::cout << "\n========== " << name << " ==========" << std::endl;
        for (auto& t : tests) {
            t();
        }
    }
};

inline void print_summary() {
    std::cout << "\n================================" << std::endl;
    std::cout << "Résultats : " << tests_passed << " passés, " 
              << tests_failed << " échoués" << std::endl;
    if (tests_failed == 0) {
        std::cout << "TOUS LES TESTS ONT REUSSI !" << std::endl;
    } else {
        std::cout << "CERTAINS TESTS ONT ECHOUE." << std::endl;
    }
    std::cout << "================================" << std::endl;
}

#endif // TEST_RUNNER_H

