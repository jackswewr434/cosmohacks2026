#include "httplib.h"
#include <iostream>
#include <mutex>
#include <string>
#include <set>
int main() {
	httplib::Server server;
	std::string latest = "{}";
	std::mutex mtx; // multithreadiing

	if (!server.set_mount_point("/", "actual website files")) {
		std::cerr << "website folder not found\n";
		return 1;
	}

	// esp32 sending the data
	server.Post("/api/data", [&](const httplib::Request& req, httplib::Response& res) {
		std::lock_guard<std::mutex> lock(mtx);
		latest = req.body;
		std::cout << "received: " << latest << "\n";
		res.set_content("{\"status\":\"ok\"}", "application/json");
		});

	// actual website reading the data
	server.Get("/api/data", [&](const httplib::Request&, httplib::Response& res) {
		std::lock_guard<std::mutex> lock(mtx);
		res.set_content(latest, "application/json");
		});
    std::set<httplib::ws::WebSocket*> clients;
	std::mutex wsMtx;
	server.WebSocket("/ws", [&](const httplib::Request&, httplib::ws::WebSocket& ws) {
	{
		std::lock_guard<std::mutex> lock(wsMtx);
		clients.insert(&ws);
	}
	std::string msg;
	while (auto type = ws.read(msg)) {
		if (type != httplib::ws::Binary) continue;
		std::lock_guard<std::mutex> lock(wsMtx);
		for (auto* c : clients) {
			if (c != &ws) c->send(msg.data(), msg.size());
		}
	}
	std::lock_guard<std::mutex> lock(wsMtx);
	clients.erase(&ws);
});
	server.listen("0.0.0.0", 8080);
	return 0;
} 