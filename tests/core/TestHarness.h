#pragma once

// Arnés mínimo basado en aserciones: sin framework externo, sin excepciones.
// Uso: TEST(name) { CHECK(cond); CHECK_EQ(a, b); }  y luego llamar a runAllTests() desde main.

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace wf::test {

struct Case {
    std::string name;
    std::function<void()> body;
};

inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}

inline int& failures() {
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(std::string name, std::function<void()> body) {
        cases().push_back({std::move(name), std::move(body)});
    }
};

// Ejecuta cada caso registrado; devuelve el código de salida del proceso (0 = todos pasaron).
inline int runAllTests() {
    int failedCases = 0;
    for (const Case& c : cases()) {
        const int before = failures();
        c.body();
        const bool ok = failures() == before;
        std::printf("[%s] %s\n", ok ? " OK " : "FAIL", c.name.c_str());
        failedCases += ok ? 0 : 1;
    }
    std::printf("%zu tests, %d failed\n", cases().size(), failedCases);
    return failedCases == 0 ? 0 : 1;
}

}  // namespace wf::test

#define TEST(name)                                                        \
    static void name();                                                   \
    static const ::wf::test::Registrar registrar_##name(#name, name);     \
    static void name()

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++::wf::test::failures();                                            \
        }                                                                        \
    } while (false)
