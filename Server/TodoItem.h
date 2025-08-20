#pragma once
#include <string>
#include <nlohmann/json.hpp>

enum class TodoStatus {
    Pending,
    Completed
};

class TodoItem {
public:
    int id;
    std::string description;
    TodoStatus status;

    TodoItem(int id, const std::string& desc) 
        : id(id), description(desc), status(TodoStatus::Pending) {}

    nlohmann::json toJson() const {
        return {
            {"id", id},
            {"description", description},
            {"status", status == TodoStatus::Pending ? "Pending" : "Completed"}
        };
    }

    static TodoItem fromJson(const nlohmann::json& j) {
        TodoItem item(j["id"], j["description"]);
        item.status = j["status"] == "Pending" ? TodoStatus::Pending : TodoStatus::Completed;
        return item;
    }
};