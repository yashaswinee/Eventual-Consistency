
#include "Simulator.h"
#include <iostream>
using namespace std;

int main() {
    Simulator simulator;

    simulator.addNode(1, 0);  // Tier 0
    simulator.addNode(2, 1);  // Tier 1
    simulator.addNode(3, 2);  // Tier 2

    simulator.increment(1);
    simulator.increment(2);
    simulator.increment(2);
    simulator.increment(3);
    simulator.increment(3);
    simulator.increment(3);

    std::cout << "Before synchronization:\n";

    for (uint32_t id = 1; id <= 3; ++id) {
        std::cout << "Node " << id
                  << " = " << simulator.fetch(id)
                  << '\n';
    }

    // Send a synchronization request
    simulator.sendState(3, 2); simulator.processMessages(); // create a slot in 2
    simulator.sendState(2, 3); simulator.processMessages(); // create token in 3
    simulator.sendState(3, 2); simulator.processMessages(); // add node 3 to 2
    simulator.sendState(2, 3); simulator.processMessages(); // drop token in node 3
    
    simulator.merge(2, 1);

    cout << "\nAfter synchronization:\n";
    for (uint32_t id = 1; id <= 3; ++id) {
        std::cout << "Node " << id
                  << " = " << simulator.fetch(id)
                  << '\n';
    }
    return 0;
}
