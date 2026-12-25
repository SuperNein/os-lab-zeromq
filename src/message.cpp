#include "message.hpp"

#include <cstring>
#include <utility>

namespace {

constexpr std::size_t header_size = sizeof(Command) + 2 * sizeof(std::uint64_t)
                                  + sizeof(std::int64_t);

} // namespace

std::vector<std::byte> serialize(const Message& message) {
    std::vector<std::byte> data(header_size + (message.path.size() + message.numbers.size()) * sizeof(int));
    auto out = data.data();

    auto write = [&](const void* source, std::size_t size) {
        if (size) {
            std::memcpy(out, source, size);
            out += size;
        }
    };

    std::uint64_t length = message.path.size();

    write(&message.command, sizeof(Command));
    write(&message.request_id, sizeof(message.request_id));
    write(&message.result, sizeof(message.result));
    write(&length, sizeof(length));

    write(message.path.data(), length * sizeof(int));
    write(message.numbers.data(), message.numbers.size() * sizeof(int));

    return data;
}

bool deserialize(std::span<const std::byte> data, Message& message) {
    if (data.size() < header_size || (data.size() - header_size) % sizeof(int)) {
        return false;
    }

    auto read = [&](void* destination, std::size_t size) {
        if (size) {
            std::memcpy(destination, data.data(), size);
            data = data.subspan(size);
        }
    };

    Message packet;
    std::uint64_t length;

    read(&packet.command, sizeof(Command));
    read(&packet.request_id, sizeof(packet.request_id));
    read(&packet.result, sizeof(packet.result));
    read(&length, sizeof(length));

    if (packet.command > Command::UNAVAILABLE || length > data.size() / sizeof(int)) {
        return false;
    }

    packet.path.resize(length);
    read(packet.path.data(), length * sizeof(int));

    packet.numbers.resize(data.size() / sizeof(int));
    read(packet.numbers.data(), data.size());

    message = std::move(packet);
    return true;
}
