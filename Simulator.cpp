
#include "Simulator.h"
#include <stdexcept>
#include <iostream>


bool Simulator::addNode(uint32_t id, uint32_t tier) {
    if (nodes.find(id) != nodes.end()) {
        return false;
    }

    nodes.emplace(id, Node{id, tier});
    return true;
}

bool Simulator::nodeExists(uint32_t id) const {
    return nodes.find(id) != nodes.end();
}

bool Simulator::increment(uint32_t id) {
    auto it = nodes.find(id);

    if (it == nodes.end()) {
        return false;
    }

    it->second.increment();
    return true;
}

int16_t Simulator::fetch(uint32_t id) const {
    auto it = nodes.find(id);

    if (it == nodes.end()) {
        throw std::out_of_range("Node does not exist");
    }

    return it->second.fetch();
}

bool Simulator::sendState(uint32_t sender, uint32_t receiver) {
    if (!nodeExists(sender) || !nodeExists(receiver)) {
        return false;
    }

    network.send(Message{
        sender,
        receiver,
        nodes.at(sender).getState()
    });
    return true;
}

void Simulator::processMessages() {
    while (network.hasMessages()) {
        Message message = network.receive();

        auto receiver = nodes.find(message.receiver);
        if (receiver == nodes.end()) {
            continue;
        }

        receiver->second.merge(message.state);
    }
}

void Simulator::merge(uint32_t senderId, uint32_t recieverId){
    sendState(senderId, recieverId); processMessages(); // create a slot in recieverId
    sendState(recieverId, senderId); processMessages(); // create token in senderId
    sendState(senderId, recieverId); processMessages(); // add node senderId to recieverId
    sendState(recieverId, senderId); processMessages(); // drop token in node senderId
}