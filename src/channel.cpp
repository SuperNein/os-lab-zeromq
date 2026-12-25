#include "channel.hpp"

#include <zmq.h>
#include <stdexcept>

Channel::Channel(const std::string& run_id, std::optional<int> id) : run_id_(run_id) {
    auto address = endpoint(id);

    context_ = zmq_ctx_new();
    if (context_) {
        receiver_ = zmq_socket(context_, ZMQ_PULL);
    }

    if (!receiver_ || zmq_bind(receiver_, address.c_str()) < 0) {
        std::runtime_error error(zmq_strerror(zmq_errno()));
        if (receiver_) {
            zmq_close(receiver_);
        }

        if (context_) {
            zmq_ctx_term(context_);
        }

        throw error;
    }
}

Channel::~Channel() {
    zmq_close(receiver_);
    zmq_ctx_term(context_);
}

std::string Channel::endpoint(std::optional<int> id) const {
    return "ipc://@" + run_id_ + "-" + (id ? std::to_string(*id) : "parent");
}

bool Channel::send(std::optional<int> destination, const Message& message) {
    auto address = endpoint(destination);
    auto data = serialize(message);

    void* socket = zmq_socket(context_, ZMQ_PUSH);
    if (!socket) {
        return false;
    }

    int linger = 2000;
    bool sent = zmq_setsockopt(socket, ZMQ_LINGER, &linger, sizeof(linger)) == 0 &&
                zmq_connect(socket, address.c_str()) == 0 &&
                zmq_send(socket, data.data(), data.size(), ZMQ_DONTWAIT) >= 0;

    zmq_close(socket);
    return sent;
}

bool Channel::receive(Message& message, int timeout_ms) {
    zmq_pollitem_t item{receiver_, 0, ZMQ_POLLIN, 0};
    if (zmq_poll(&item, 1, timeout_ms) <= 0) {
        return false;
    }

    zmq_msg_t packet;
    zmq_msg_init(&packet);

    bool ok = false;
    if (zmq_msg_recv(&packet, receiver_, ZMQ_DONTWAIT) >= 0) {
        auto bytes = static_cast<const std::byte*>(zmq_msg_data(&packet));
        ok = deserialize({bytes, zmq_msg_size(&packet)}, message);
    }

    zmq_msg_close(&packet);

    return ok;
}
