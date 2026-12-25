#pragma once

#include "message.hpp"

#include <optional>
#include <string>

class Channel {
public:
    explicit Channel(const std::string& run_id, std::optional<int> id = std::nullopt);
    ~Channel();

    Channel(const Channel&) = delete;
    Channel& operator=(const Channel&) = delete;

    bool send(std::optional<int> destination, const Message& message);
    bool receive(Message& message, int timeout_ms);

private:
    std::string endpoint(std::optional<int> id) const;

    std::string run_id_;
    void* context_ = nullptr;
    void* receiver_ = nullptr;
};
