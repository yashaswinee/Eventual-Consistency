#include "Node.h"
#include <cstdint>

// constructor
Node::Node(uint32_t node_id, uint32_t node_tier)
    : id(node_id), tier(node_tier), sck(0), dck(0), val(0) {}

// getter and setters
uint32_t Node::getId() const {return id;}
uint32_t Node::getTier() const {return tier;}
void Node::increment() {val++;}
int16_t Node::fetch() const {return val;}

NodeState Node::getState() const{
    return NodeState{id, tier, sck, dck, val, slots, tokens};
}


void Node::merge(const NodeState& sender){
    // update val and remove slot
    auto slotIt = slots.find(sender.id);
    if(slotIt != slots.end()){
        auto removeTokIt = sender.tokens.find(id);
        if(removeTokIt != sender.tokens.end() &&
            removeTokIt->second.sck == slotIt->second.sck &&
            removeTokIt->second.dck == slotIt->second.dck
        ){
            val+= removeTokIt->second.val;
            slots.erase(slotIt);
        }
    }

    // remove token from lower tier (sender)
    auto tokIt = tokens.find(sender.id);
    if(tokIt != tokens.end()){
        auto senderSlotIt = sender.slots.find(id);
        bool slotDoesntExists = (senderSlotIt == sender.slots.end()) || 
                            (senderSlotIt->second.sck != tokIt->second.sck) ||
                            (senderSlotIt->second.dck != tokIt->second.dck);
        
        if(slotDoesntExists && sender.dck >= tokIt->second.dck){
            tokens.erase(tokIt);
        }
    }

    // create new token in sneder
    auto remoteSlotIt = sender.slots.find(id);
    if (remoteSlotIt != sender.slots.end() &&
        remoteSlotIt->second.sck == sck &&
        val > 0 &&
        tokens.find(sender.id) == tokens.end()) {
        tokens[sender.id] = Token{sck, remoteSlotIt->second.dck, val};
        val = 0;
        ++sck;
    }

    // create new slot in reciever
    if (sender.tier > tier &&
        sender.val > 0 &&
        slots.find(sender.id) == slots.end()) {
        ++dck;
        slots[sender.id] = Slot{sender.sck, dck};
    }

}