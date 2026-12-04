#pragma once

#include "Node.h"
#include "Network.h"
#include <map>

using namespace std;

class Simulator {
private:
    map<uint32_t, Node> nodes;
    map<uint32_t, uint32_t> receivedSnapshots; // node id, counter value
    Network network;

public:
    bool addNode(uint32_t id, uint32_t tier);

    bool increment(uint32_t id);

    int16_t fetch(uint32_t id) const;

    bool sendState(uint32_t sender, uint32_t receiver);

    void processMessages();

    bool nodeExists(uint32_t id) const;

    void merge(uint32_t senderId, uint32_t recieverId);
};
