#pragma once
#include <cstdint>
#include <map>
using namespace std;

struct Slot{
    uint32_t sck=0;
    uint32_t dck=0;
};

struct Token{
    uint32_t sck=0;
    uint32_t dck=0;
    int16_t val=0;
};

struct NodeState{
    uint32_t id=0;
    uint32_t tier=0;
    uint32_t sck=0;
    uint32_t dck=0;
    int16_t val=0;
    map<uint32_t, Slot> slots;
    map<uint32_t, Token> tokens;
};

// interface to send data between nodes
struct Message {
    uint32_t sender;
    uint32_t receiver;
    NodeState state;
};
