#include "Node.h"
#include "httplib.h"
#include "json.hpp"

#include <chrono>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace std;

using json = nlohmann::json;

json serializeState(const NodeState& s) {
    json j;
    j["id"] = s.id;
    j["tier"] = s.tier;
    j["sck"] = s.sck;
    j["dck"] = s.dck;
    j["val"] = s.val;

    j["slots"] = json::object();
    for (const auto& [srcId, slot] : s.slots) {
        j["slots"][to_string(srcId)] = {{"sck", slot.sck}, {"dck", slot.dck}};
    }

    j["tokens"] = json::object();
    for (const auto& [dstId, tok] : s.tokens) {
        j["tokens"][to_string(dstId)] = {{"sck", tok.sck}, {"dck", tok.dck}, {"val", tok.val}};
    }
    return j;
}

NodeState deserializeState(const json& j) {
    NodeState s;
    s.id = j.at("id").get<uint32_t>();
    s.tier = j.at("tier").get<uint32_t>();
    s.sck = j.at("sck").get<uint32_t>();
    s.dck = j.at("dck").get<uint32_t>();
    s.val = j.at("val").get<int64_t>();

    if (j.contains("slots")) {
        for (auto& [k, v] : j["slots"].items()) {
            s.slots[stoul(k)] = Slot{v.at("sck").get<uint32_t>(), v.at("dck").get<uint32_t>()};
        }
    }
    if (j.contains("tokens")) {
        for (auto& [k, v] : j["tokens"].items()) {
            s.tokens[stoul(k)] = Token{
                v.at("sck").get<uint32_t>(),
                v.at("dck").get<uint32_t>(),
                v.at("val").get<int64_t>()
            };
        }
    }
    return s;
}

vector<string> splitPeers(const string& peersStr) {
    vector<string> peers;
    stringstream ss(peersStr);
    string item;
    while (getline(ss, item, ',')) {
        if (!item.empty()) peers.push_back(item);
    }
    return peers;
}

int main(int argc, char* argv[]) {
    uint32_t id = 1, tier = 0;
    int port = 8001;
    vector<string> peers;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--id" && i + 1 < argc) id = stoul(argv[++i]);
        else if (arg == "--tier" && i + 1 < argc) tier = stoul(argv[++i]);
        else if (arg == "--port" && i + 1 < argc) port = stoi(argv[++i]);
        else if (arg == "--peers" && i + 1 < argc) peers = splitPeers(argv[++i]);
    }

    Node node(id, tier);
    mutex mtx;

    // Sends NodeState to all peers every 500ms
    thread gossip([&]() {
        while (true) {
            this_thread::sleep_for(chrono::milliseconds(500));
            string payload;
            {
                lock_guard<mutex> lock(mtx);
                payload = serializeState(node.getState()).dump();
            }
            for (const auto& peer : peers) {
                httplib::Client cli("http://" + peer);
                cli.set_connection_timeout(0, 300000); // 300ms timeout
                cli.set_read_timeout(0, 300000);
                cli.Post("/merge", payload, "application/json");
            }
        }
    });
    gossip.detach();

    // HTTP API Server
    httplib::Server srv;

    srv.Post("/increment", [&](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(mtx);
        node.increment();
        res.set_content(json{{"id", node.getId()}, {"val", node.fetch()}}.dump(), "application/json");
    });

    srv.Get("/fetch", [&](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(mtx);
        res.set_content(json{{"id", node.getId()}, {"val", node.fetch()}}.dump(), "application/json");
    });

    srv.Get("/state", [&](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(mtx);
        res.set_content(serializeState(node.getState()).dump(2), "application/json");
    });

    srv.Post("/merge", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            NodeState remote = deserializeState(json::parse(req.body));
            lock_guard<mutex> lock(mtx);
            node.merge(remote);
            res.status = 200;
        } catch (const exception& e) {
            res.status = 400;
            res.set_content(e.what(), "text/plain");
        }
    });

    cout << "Node " << id << " (Tier " << tier << ") listening on port " << port << endl;
    srv.listen("0.0.0.0", port);
    return 0;
}