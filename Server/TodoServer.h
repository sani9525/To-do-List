#pragma once

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <unordered_set>

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = net::ip::tcp;

class TodoServer {
public:
    TodoServer(unsigned short port);
    ~TodoServer();
    
    void start();
    void stop();
    
private:
    class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
    public:
        explicit WebSocketSession(tcp::socket&& socket, TodoServer* server);
        
        void run();
        void send(const std::string& message);
        
    private:
        void on_accept(beast::error_code ec);
        void do_read();
        void on_read(beast::error_code ec, std::size_t bytes_transferred);
        void on_write(beast::error_code ec, std::size_t bytes_transferred);
        void handle_message(const std::string& message);
        
        websocket::stream<beast::tcp_stream> ws_;
        beast::flat_buffer buffer_;
        std::string write_msg_;
        TodoServer* server_;
    };
    
    void do_accept();
    void on_accept(beast::error_code ec, tcp::socket socket);
    void broadcast_message(const std::string& message);
    void add_session(std::shared_ptr<WebSocketSession> session);
    void remove_session(std::shared_ptr<WebSocketSession> session);
    
    // Todo management methods
    nlohmann::json add_todo(const nlohmann::json& todo_data);
    nlohmann::json get_todos();
    nlohmann::json update_todo(int id, const nlohmann::json& todo_data);
    nlohmann::json delete_todo(int id);
    
    net::io_context ioc_;
    tcp::acceptor acceptor_;
    unsigned short port_;
    std::thread server_thread_;
    std::atomic<bool> running_;
    
    // Session management
    std::unordered_set<std::shared_ptr<WebSocketSession>> sessions_;
    std::mutex sessions_mutex_;
    
    // Todo storage (in-memory for this example)
    std::vector<nlohmann::json> todos_;
    std::mutex todos_mutex_;
    int next_todo_id_;
};