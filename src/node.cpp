#include "node.hpp"

#include <algorithm>
#include <numeric>

Node::Node(int id, const std::string& run_id) : id_(id), channel_(run_id, id) {}

void Node::run() {
    Message message;

    while (channel_.receive(message, -1)) {
        if (message.path.empty()) {
            continue;
        }

        if (message.is_reply() || message.path.back() != id_) {
            forward(message);
        } else if (message.command == Command::EXEC) {
            execute(message);
        } else if (message.command == Command::PING) {
            ping(message);
        }
    }
}

void Node::forward(const Message& message) {
    auto it = std::find(message.path.begin(), message.path.end(), id_);
    if (it == message.path.end()) {
        return;
    }

    if (message.is_reply()) {
        std::optional<int> previous;
        if (it != message.path.begin()) {
            previous = *(it - 1);
        }

        channel_.send(previous, message);
    } else if (!channel_.send(*(it + 1), message)) {
        reply(message, Command::UNAVAILABLE, 0);
    }
}

void Node::execute(const Message& message) {
    auto sum = std::accumulate(message.numbers.begin(), message.numbers.end(), message.result);
    reply(message, Command::RESULT, sum);
}

void Node::ping(const Message& message) {
    reply(message, Command::RESULT, 1);
}

void Node::reply(const Message& request, Command status, std::int64_t result) {
    Message response;
    response.command = status;
    response.request_id = request.request_id;
    response.path = request.path;
    response.result = result;

    forward(response);
}
