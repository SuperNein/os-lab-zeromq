#include "channel.hpp"
#include "process.hpp"
#include "tree.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <poll.h>
#include <sstream>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <unistd.h>

namespace {

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

struct Request {
    int id;
    int remaining;
    std::istringstream input;
    Clock::time_point deadline{};
};

class Parent {
public:
    void run();

private:
    void read_lines(std::string_view data);
    void handle(std::string line);

    void create(int id);
    void remove(int id);
    void execute(int id, std::istringstream& input);
    void send_batch(Request& request, std::int64_t sum);
    bool ping(const std::vector<int>& path);

    bool send(Message& message);
    void finish(const Message& response);
    void receive(int timeout_ms);
    void drain();

    std::string buffer_;
    std::string run_id_ = "os-lab-" + std::to_string(getpid());

    Channel channel_{run_id_};
    Tree tree_;
    std::unordered_map<int, Process> processes_;

    std::unordered_map<std::uint64_t, Request> pending_;
    std::uint64_t sequence_ = 0;
};

bool Parent::send(Message& message) {
    for (int id : message.path) {
        if (!processes_.at(id).is_running()) {
            return false;
        }
    }

    message.request_id = ++sequence_;
    return channel_.send(message.path.front(), message);
}

bool Parent::ping(const std::vector<int>& path) {
    Message message;
    message.path = path;

    if (!send(message)) {
        return false;
    }

    auto deadline = Clock::now() + 2s;
    Message response;

    while (Clock::now() < deadline) {
        if (!channel_.receive(response, 20)) {
            continue;
        }

        if (response.request_id == message.request_id) {
            return response.command == Command::RESULT;
        }

        finish(response);
    }

    return false;
}

void Parent::create(int id) {
    if (tree_.contains(id)) {
        std::cout << "Error: Already exists\n";
        return;
    }

    auto path = tree_.path_to(id);
    if (!path.empty() && !ping(path)) {
        std::cout << "Error: Parent is unavailable\n";
        return;
    }

    try {
        processes_.try_emplace(id, CHILD_PATH, id, run_id_);
    } catch (const std::system_error& error) {
        std::cout << "Error: " << error.what() << '\n';
        return;
    }

    path.push_back(id);
    if (!ping(path)) {
        processes_.erase(id);
        std::cout << "Error: Cannot start node\n";
        return;
    }

    tree_.insert(id);

    std::cout << "Ok: " << processes_.at(id).get_pid() << '\n';
}

void Parent::remove(int id) {
    if (!ping(tree_.path_to(id))) {
        std::cout << "Error: Node is unavailable\n";
        return;
    }

    auto available = [this](int candidate) {
        return ping(tree_.path_to(candidate));
    };

    if (!tree_.remove(id, available)) {
        std::cout << "Error: No available replacement\n";
        return;
    }

    processes_.erase(id);

    std::cout << "Ok\n";
}

void Parent::execute(int id, std::istringstream& input) {
    int count;
    if (!(input >> count) || count < 1 || count > 100000000) {
        std::cout << "Error:" << id << ": Invalid count\n";
        return;
    }

    Request request{id, count, std::move(input)};
    send_batch(request, 0);
}

void Parent::send_batch(Request& request, std::int64_t sum) {
    constexpr int batch_size = 256 * 1024;
    int count = std::min(request.remaining, batch_size);

    Message message;
    message.command = Command::EXEC;
    message.path = tree_.path_to(request.id);
    message.result = sum;
    message.numbers.resize(count);

    for (int& value : message.numbers) {
        if (!(request.input >> value)) {
            std::cout << "Error:" << request.id << ": Invalid numbers\n";
            return;
        }
    }

    request.remaining -= count;
    if (request.remaining == 0) {
        request.input >> std::ws;
        if (!request.input.eof()) {
            std::cout << "Error:" << request.id << ": Invalid numbers\n";
            return;
        }
    }

    if (!send(message)) {
        std::cout << "Error:" << request.id << ": Node is unavailable\n";
        return;
    }

    request.deadline = Clock::now() + 2s;
    pending_.emplace(message.request_id, std::move(request));
}

void Parent::finish(const Message& response) {
    auto entry = pending_.extract(response.request_id);
    if (entry.empty()) {
        return;
    }

    auto& request = entry.mapped();
    if (response.command != Command::RESULT) {
        std::cout << "Error:" << request.id << ": Node is unavailable\n";
    } else if (request.remaining > 0) {
        send_batch(request, response.result);
    } else {
        std::cout << "Ok:" << request.id << ": " << response.result << '\n';
    }
}

void Parent::receive(int timeout_ms) {
    Message response;

    while (!pending_.empty() && channel_.receive(response, timeout_ms)) {
        finish(response);
        timeout_ms = 0;
    }

    auto now = Clock::now();

    for (auto it = pending_.begin(); it != pending_.end();) {
        if (now >= it->second.deadline) {
            std::cout << "Error:" << it->second.id << ": Node is unavailable\n";
            it = pending_.erase(it);
        } else {
            ++it;
        }
    }
}

void Parent::drain() {
    while (!pending_.empty()) {
        receive(20);
    }
}

void Parent::handle(std::string line) {
    std::istringstream input(std::move(line));
    std::string command;
    int id;

    if (!(input >> command)) {
        return;
    }

    if (!(input >> id) || (command != "create" && command != "remove" &&
                           command != "exec" && command != "ping")) {
        std::cout << "Error: Invalid command\n";
        return;
    }

    if (command == "remove") {
        drain();
    }

    if (command == "create") {
        create(id);
    } else if (!tree_.contains(id)) {
        if (command == "exec") {
            std::cout << "Error:" << id << ": Not found\n";
        } else {
            std::cout << "Error: Not found\n";
        }
    } else if (command == "remove") {
        remove(id);
    } else if (command == "ping") {
        bool available = ping(tree_.path_to(id));
        std::cout << "Ok: " << available << '\n';
    } else {
        execute(id, input);
    }
}

void Parent::read_lines(std::string_view data) {
    auto end = data.find('\n');

    while (end != std::string_view::npos) {
        buffer_.append(data.substr(0, end));
        handle(std::move(buffer_));
        buffer_.clear();

        data.remove_prefix(end + 1);
        end = data.find('\n');
    }

    buffer_.append(data);
}

void Parent::run() {
    pollfd input{STDIN_FILENO, POLLIN, 0};

    while (true) {
        if (!pending_.empty()) {
            receive(0);
        }

        std::cout.flush();

        if (poll(&input, 1, pending_.empty() ? 500 : 5) <= 0) {
            for (auto& entry : processes_) {
                entry.second.is_running();
            }

            continue;
        }

        char chunk[8192];
        auto size = read(STDIN_FILENO, chunk, sizeof(chunk));
        if (size <= 0) {
            handle(std::move(buffer_));
            drain();
            return;
        }

        read_lines({chunk, static_cast<std::size_t>(size)});
    }
}

} // namespace

int main() {
    try {
        Parent parent;
        parent.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
