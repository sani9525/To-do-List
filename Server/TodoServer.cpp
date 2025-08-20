#include "TodoServer.h"
#include <iostream>

TodoServer::TodoServer(unsigned short port) 
    : acceptor_(ioc_), port_(port), running_(false), next_todo_id_(1) {
}

TodoServer::~TodoServer() {
    stop();
}

void TodoServer::start() {
    try {
        // Open the acceptor
        tcp::endpoint endpoint{tcp::v4(), port_};
        acceptor_.open(endpoint.protocol());
        acceptor_.set_option(net::socket_base::reuse_address(true));
        acceptor_.bind(endpoint);
        acceptor_.listen(net::socket_base::max_listen_connections);
        
        running_ = true;
        
        std::cout << "Todo WebSocket server started on port " << port_ << std::endl;
        
        // Start accepting connections
        do_accept();
        
        // Run the I/O service in a separate thread
        server_thread_ = std::thread([this]() {
            ioc_.run();
        });
        
    } catch (std::exception const& e) {
        std::cerr << "Error starting server: " << e.what() << std::endl;
    }
}

void TodoServer::stop() {
    if (running_) {
        running_ = false;
        
        // Stop the acceptor
        if (acceptor_.is_open()) {
            acceptor_.close();
        }
        
        // Stop the I/O context
        ioc_.stop();
        
        // Wait for the server thread to finish
        if (server_thread_.joinable()) {
            server_thread_.join();
        }
        
        std::cout << "Server stopped" << std::endl;
    }
}

void TodoServer::do_accept() {
    acceptor_.async_accept(
        net::make_strand(ioc_),
        [this](beast::error_code ec, tcp::socket socket) {
            on_accept(ec, std::move(socket));
        });
}

void TodoServer::on_accept(beast::error_code ec, tcp::socket socket) {
    if (ec) {
        std::cerr << "Accept error: " << ec.message() << std::endl;
        return;
    }
    
    std::cout << "New WebSocket connection accepted" << std::endl;
    
    // Create a new WebSocket session and run it
    auto session = std::make_shared<WebSocketSession>(std::move(socket), this);
    add_session(session);
    session->run();
    
    // Accept the next connection
    if (running_) {
        do_accept();
    }
}

void TodoServer::broadcast_message(const std::string& message) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    std::cout << "Broadcasting message to " << sessions_.size() << " clients: " << message << std::endl;
    for (auto& session : sessions_) {
        session->send(message);
    }
}

void TodoServer::add_session(std::shared_ptr<WebSocketSession> session) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    sessions_.insert(session);
    std::cout << "Session added. Total sessions: " << sessions_.size() << std::endl;
}

void TodoServer::remove_session(std::shared_ptr<WebSocketSession> session) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    sessions_.erase(session);
    std::cout << "Session removed. Total sessions: " << sessions_.size() << std::endl;
}

// Todo management methods
nlohmann::json TodoServer::add_todo(const nlohmann::json& todo_data) {
    std::lock_guard<std::mutex> lock(todos_mutex_);
    
    std::cout << "Adding new todo: " << todo_data.dump() << std::endl;
    
    nlohmann::json new_todo;
    new_todo["id"] = next_todo_id_++;
    new_todo["description"] = todo_data["description"];
    new_todo["completed"] = false;
    
    todos_.push_back(new_todo);
    
    std::cout << "Todo added with ID: " << new_todo["id"] << std::endl;
    
    // Broadcast the new todo to all connected clients
    nlohmann::json broadcast_msg;
    broadcast_msg["type"] = "todo_added";
    broadcast_msg["data"] = new_todo;
    broadcast_message(broadcast_msg.dump());
    
    return new_todo;
}

nlohmann::json TodoServer::get_todos() {
    std::lock_guard<std::mutex> lock(todos_mutex_);
    std::cout << "Returning " << todos_.size() << " todos" << std::endl;
    return nlohmann::json{{"todos", todos_}};
}

nlohmann::json TodoServer::update_todo(int id, const nlohmann::json& todo_data) {
    std::lock_guard<std::mutex> lock(todos_mutex_);
    
    std::cout << "Updating todo " << id << ": " << todo_data.dump() << std::endl;
    
    for (auto& todo : todos_) {
        if (todo["id"] == id) {
            // Update the todo with new data
            for (auto& [key, value] : todo_data.items()) {
                if (key != "id") { // Don't allow ID changes
                    todo[key] = value;
                }
            }
            
            std::cout << "Todo " << id << " updated successfully" << std::endl;
            
            // Broadcast the updated todo
            nlohmann::json broadcast_msg;
            broadcast_msg["type"] = "todo_updated";
            broadcast_msg["data"] = todo;
            broadcast_message(broadcast_msg.dump());
            
            return todo;
        }
    }
    
    std::cout << "Todo " << id << " not found" << std::endl;
    return nlohmann::json{{"error", "Todo not found"}};
}

nlohmann::json TodoServer::delete_todo(int id) {
    std::lock_guard<std::mutex> lock(todos_mutex_);
    
    for (auto it = todos_.begin(); it != todos_.end(); ++it) {
        if ((*it)["id"] == id) {
            todos_.erase(it);
            
            std::cout << "Todo " << id << " deleted" << std::endl;
            
            // Broadcast the deletion
            nlohmann::json broadcast_msg;
            broadcast_msg["type"] = "todo_deleted";
            broadcast_msg["data"] = nlohmann::json{{"id", id}};
            broadcast_message(broadcast_msg.dump());
            
            return nlohmann::json{{"success", true}};
        }
    }
    
    return nlohmann::json{{"error", "Todo not found"}};
}

// WebSocketSession implementation
TodoServer::WebSocketSession::WebSocketSession(tcp::socket&& socket, TodoServer* server)
    : ws_(std::move(socket)), server_(server) {
}

void TodoServer::WebSocketSession::run() {
    // Set WebSocket options
    ws_.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
    ws_.set_option(websocket::stream_base::decorator(
        [](websocket::response_type& res) {
            res.set(http::field::server, "Todo Server");
        }));
    
    // Accept the WebSocket handshake
    ws_.async_accept(
        [self = shared_from_this()](beast::error_code ec) {
            self->on_accept(ec);
        });
}

void TodoServer::WebSocketSession::send(const std::string& message) {
    net::post(ws_.get_executor(),
        [self = shared_from_this(), message]() {
            self->write_msg_ = message;
            self->ws_.async_write(
                net::buffer(self->write_msg_),
                [self](beast::error_code ec, std::size_t bytes_transferred) {
                    self->on_write(ec, bytes_transferred);
                });
        });
}

void TodoServer::WebSocketSession::on_accept(beast::error_code ec) {
    if (ec) {
        std::cerr << "WebSocket accept error: " << ec.message() << std::endl;
        server_->remove_session(shared_from_this());
        return;
    }
    
    std::cout << "WebSocket connection established" << std::endl;
    
    // Send current todos to the newly connected client
    auto todos = server_->get_todos();
    nlohmann::json welcome_msg;
    welcome_msg["type"] = "initial_todos";
    welcome_msg["data"] = todos;
    send(welcome_msg.dump());
    
    // Start reading messages
    do_read();
}

void TodoServer::WebSocketSession::do_read() {
    ws_.async_read(
        buffer_,
        [self = shared_from_this()](beast::error_code ec, std::size_t bytes_transferred) {
            self->on_read(ec, bytes_transferred);
        });
}

void TodoServer::WebSocketSession::on_read(beast::error_code ec, std::size_t bytes_transferred) {
    if (ec == websocket::error::closed) {
        std::cout << "WebSocket connection closed by client" << std::endl;
        server_->remove_session(shared_from_this());
        return;
    }
    
    if (ec) {
        std::cerr << "WebSocket read error: " << ec.message() << std::endl;
        server_->remove_session(shared_from_this());
        return;
    }
    
    // Handle the received message
    std::string message = beast::buffers_to_string(buffer_.data());
    buffer_.consume(buffer_.size());
    
    std::cout << "Received message: " << message << std::endl;
    
    handle_message(message);
    
    // Continue reading
    do_read();
}

void TodoServer::WebSocketSession::on_write(beast::error_code ec, std::size_t bytes_transferred) {
    if (ec) {
        std::cerr << "WebSocket write error: " << ec.message() << std::endl;
        server_->remove_session(shared_from_this());
        return;
    }
}

void TodoServer::WebSocketSession::handle_message(const std::string& message) {
    try {
        auto json_msg = nlohmann::json::parse(message);
        std::string action = json_msg["action"];
        
        std::cout << "Handling action: " << action << std::endl;
        
        nlohmann::json response;
        
        if (action == "add_todo") {
            auto result = server_->add_todo(json_msg["data"]);
            response["type"] = "add_todo_response";
            response["data"] = result;
        }
        else if (action == "get_todos") {
            auto result = server_->get_todos();
            response["type"] = "get_todos_response";
            response["data"] = result;
        }
        else if (action == "update_todo") {
            int id = json_msg["data"]["id"];
            auto result = server_->update_todo(id, json_msg["data"]);
            response["type"] = "update_todo_response";
            response["data"] = result;
        }
        else if (action == "delete_todo") {
            int id = json_msg["data"]["id"];
            auto result = server_->delete_todo(id);
            response["type"] = "delete_todo_response";
            response["data"] = result;
        }
        else {
            std::cout << "Unknown action: " << action << std::endl;
            response["type"] = "error";
            response["data"] = nlohmann::json{{"message", "Unknown action: " + action}};
        }
        
        std::cout << "Sending response: " << response.dump() << std::endl;
        send(response.dump());
        
    } catch (std::exception& e) {
        std::cerr << "Error handling message: " << e.what() << std::endl;
        nlohmann::json error_response;
        error_response["type"] = "error";
        error_response["data"] = nlohmann::json{{"message", "Invalid message format: " + std::string(e.what())}};
        send(error_response.dump());
    }
}