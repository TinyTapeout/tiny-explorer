#include "fetsim.h"

#include <cstdlib>

static void require(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}

static void settle(Circuit& circuit) {
    require(circuit.settle(100) >= 0, "circuit did not settle");
    require(circuit.is_settled(), "circuit still has pending work");
}

static int value(const Circuit& circuit, int wire) {
    return circuit.wire_data[wire] & Circuit::V_MASK;
}

static void test_inverter() {
    CircuitBuilder b;
    b.add_fet(2, 0, 3, FET::N, -1);
    b.add_fet(2, 1, 3, FET::P, -1);
    auto c = b.build();
    settle(c);
    require(value(c, 3) == 1, "inverter must start high for a low input");
    c.set_signal(2, 1);
    settle(c);
    require(value(c, 3) == 0, "inverter must fall for a high input");
    c.set_signal(2, 0);
    settle(c);
    require(value(c, 3) == 1, "inverter must rise for a low input");
}

static void test_initialized_fanout_is_revisited() {
    // Reduced from an extracted SKY130 circuit. Wire numbering preserves the
    // traversal order that first initializes wire 12 high and output 7 low,
    // then changes wire 12 low while visiting another conducting component.
    // Undriven input wires retain the simulator's initial value of zero.
    CircuitBuilder b;
    b.add_fet(12, 0, 7, FET::N, -1);
    b.add_fet(12, 1, 7, FET::P, -1);
    b.add_fet(2, 1, 19, FET::P, -1);
    b.add_fet(3, 6, 16, FET::P, -1);
    b.add_fet(4, 1, 13, FET::P, -1);
    b.add_fet(5, 12, 14, FET::N, -1);
    b.add_fet(6, 0, 12, FET::N, -1);
    b.add_fet(6, 13, 15, FET::P, -1);
    b.add_fet(8, 1, 6, FET::P, -1);
    b.add_fet(9, 17, 18, FET::N, -1);
    b.add_fet(10, 12, 15, FET::P, -1);
    b.add_fet(11, 1, 5, FET::P, -1);
    b.add_fet(17, 0, 10, FET::N, -1);
    b.add_fet(19, 21, 22, FET::N, -1);
    b.add_fet(20, 0, 9, FET::N, -1);
    b.add_fet(21, 1, 20, FET::P, -1);

    auto c = b.build();
    settle(c);
    require(value(c, 12) == 0, "inverter input must settle low");
    require(value(c, 7) == 1,
            "initialized inverter output must be recomputed when its input changes");
}

int main() {
    test_inverter();
    test_initialized_fanout_is_revisited();
    std::puts("PASS inverter transitions and initialization fanout regression");
}
