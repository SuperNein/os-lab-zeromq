#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

enum class Command : std::uint8_t {
    EXEC,
    PING,
    RESULT,
    UNAVAILABLE
};

struct Message {
    Command command = Command::PING;
    std::uint64_t request_id = 0;
    std::vector<int> path;
    std::vector<int> numbers;
    std::int64_t result = 0;

    bool is_reply() const {
        return command == Command::RESULT || command == Command::UNAVAILABLE;
    }
};

std::vector<std::byte> serialize(const Message& message);
bool deserialize(std::span<const std::byte> data, Message& message);
