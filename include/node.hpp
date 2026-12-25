#pragma once

#include "channel.hpp"
#include "message.hpp"

#include <cstdint>
#include <string>

class Node {
public:
    Node(int id, const std::string& run_id);
    void run();

private:
    void forward(const Message& message);
    void execute(const Message& message);
    void ping(const Message& message);
    void reply(const Message& request, Command status, std::int64_t result);

    int id_;
    Channel channel_;
};
