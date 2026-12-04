
#include "Network.h"
#include <stdexcept>

void Network::send(const Message& message) {
    messages.push(message);
}

bool Network::hasMessages() const {
    return !messages.empty();
}

Message Network::receive() {
    if (messages.empty()) {
        throw std::runtime_error("No messages available");
    }

    Message message = messages.front();
    messages.pop();

    return message;
}
