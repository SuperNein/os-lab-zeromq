#include "process.hpp"

#include <cerrno>
#include <csignal>
#include <system_error>

#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

Process::Process(const std::string& binary_path, int id, const std::string& run_id) {
    auto number = std::to_string(id);
    auto parent = getpid();

    pid_ = fork();
    if (pid_ < 0) {
        throw std::system_error(errno, std::generic_category(), "fork");
    }

    if (pid_ == 0) {
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) < 0 || getppid() != parent) {
            _exit(127);
        }

        execl(binary_path.c_str(), binary_path.c_str(), number.c_str(), run_id.c_str(), nullptr);
        _exit(127);
    }
}

Process::~Process() {
    stop();
}

pid_t Process::get_pid() const noexcept {
    return pid_;
}

bool Process::is_running() {
    if (pid_ < 0) {
        return false;
    }

    pid_t result;
    do {
        result = waitpid(pid_, nullptr, WNOHANG);
    } while (result < 0 && errno == EINTR);

    if (result != 0) {
        pid_ = -1;
    }

    return result == 0;
}

void Process::stop() noexcept {
    if (pid_ > 0) {
        kill(pid_, SIGKILL);

        while (waitpid(pid_, nullptr, 0) < 0 && errno == EINTR) {}
        pid_ = -1;
    }
}
