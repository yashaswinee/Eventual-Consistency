#pragma once
#include "Message.h"
using namespace std;

class Node{
    private:
        uint32_t id;
        uint32_t tier;
        uint32_t sck;
        uint32_t dck;
        int16_t val;
        map<uint32_t, Slot> slots;
        map<uint32_t, Token> tokens;

    public:
        Node(uint32_t id, uint32_t tier);

        uint32_t getId() const;
        uint32_t getTier() const;

        void increment();
        int16_t fetch() const;

        NodeState getState() const;
        void merge(const NodeState& remote);
};
