#pragma once

#include "Message.h"
#include <queue>
using namespace std;

class Network {
private:
    queue<Message> messages;

public:
    void send(const Message& message);

    bool hasMessages() const;

    Message receive();
};
