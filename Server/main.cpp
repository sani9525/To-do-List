#include "TodoServer.h"
#include <iostream>
#include <csignal>
#include <memory>

std::unique_ptr<TodoServer> server;

void signal_handler(int signal) {
    std::cout << "\nReceived signal " << signal << ". Shutting down server..." << std::endl;
    if (server) {
        server->stop();
    }
    exit(0);
}

int main() {
    // Set up signal handler for graceful shutdown
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
    
    try {
        // Create and start the server on port 8080
        server = std::make_unique<TodoServer>(8081);
        server->start();
        
        std::cout << "Todo WebSocket server is running..." << std::endl;
        std::cout << "Press Ctrl+C to stop the server" << std::endl;
        
        // Keep the main thread alive
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (std::exception const& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}