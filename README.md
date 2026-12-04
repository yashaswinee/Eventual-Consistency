# Implementation of eventual consistency

### Characterisitics
1. Tiered Hierarchy - node 0 behaves like god node. Higher tier snowballs the increment value to lower tier nodes
2. Two way flow - local increments are bubbled to Tier 0, the aggregate propogates back outward through normal state merges. 


### 4 major steps

- Node j - lower tier node (eg: 0)
- Node i - higher tier node (eg: 1)

1. Create Slots: Node j sees higher-tier node and creates a `slot` tagged with (sck, dck) in lower-tier node j.
2. Create Tokens: Node i sees the slot, moves local value into a `token` ((sck, dck), val), resets val (of higher-tier node) to 0 and increments sck.
3. Fill Slots: Node j matches token to its slot, adds the token val and then deletes the slot (prevents double counting)
4. Discard Tokens: Node i sees the slot is gone and dck is incremented hence deletes the token. 


### what happens when crashed at each stage

| Stage | Message Dropped | Message Duplicated / Reordered | Why Value Stays Safe |
| :--- | :--- | :--- | :--- |
| **1. Create Slot** (`3 -> 2`) | Node 2 never creates `slots[3]`. Node 3 still holds `val = 3`. | Search for node is found on Node 2, so duplicate messages are ignored. | No value has moved yet; `val = 3` remains on Node 3. |
| **2. Create Token** (`2 -> 3`) | Node 3 never creates `tokens[2]`. Node 2 keeps `slots[3] = (0, 1)` and resends it on the next sync. | Once Node 3 creates `tokens[2]`, its `sck` increments (`0 → 1`). Any duplicate `slots[3] = (0, 1)` fails `slot.sck == sck` and is ignored. | Incrementing `sck` ensures a slot can only ever spawn **one** token. |
| **3. Fill Slot** (`3 -> 2`) | Node 2 never absorbs the token. Node 3 still holds `tokens[2] = (0, 1, 3)` and keeps resending it until Step 4 clears it. | Node 2 deletes `slots[3]` immediately upon absorbing the token. Any duplicate token finds no matching slot and is ignored. | Deleting `slots[3]` on first match guarantees **no double-counting**. |
| **4. Discard Token** (`2 -> 3`) | Node 3 keeps `tokens[2]` longer and resends it. Node 2 ignores it (no matching slot) and replies with its state (`dck = 1, slots = {}`), which clears the token. | `tokens.find(2)` is already empty on Node 3, so duplicate Step 4 messages are no-ops. | Checking `remote.dck >= token.dck` prevents an old, reordered Step 0/1 message (where `slots[3]` didn't exist yet and `dck == 0`) from prematurely deleting the token. |

<img src="flow.png" alt="FLow" width="70%">

## Run commands

```
g++ -std=c++17 -Wall -Wextra main.cpp Node.cpp Network.cpp Simulator.cpp -o simulator
```

### Docker Run Commands

1. build and start all 3 nodes
```docker compose up --build -d```

2. check status and logs
```docker compose ps```
```docker compose logs -f```

3. use the counter
```
curl -X POST localhost:8003/increment   # increment on node3 (tier 2)
curl localhost:8001/fetch               # read the value on node1 (tier 0)
curl localhost:8002/state               # full internal state (slots, tokens, sck, dck)
```

4. stop and remove everything
```docker compose down```


## References

- Paulo Sérgio Almeida and Carlos Baquero. **Scalable Eventually Consistent Counters over Unreliable Networks.** *Distributed Computing*, 32(1):69–89, 2019. (Preprint: [arXiv:1307.3207](https://arxiv.org/abs/1307.3207))
