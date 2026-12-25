#pragma once

#include <string>
#include <sys/types.h>

class Process {
public:
    Process(const std::string& binary_path, int id, const std::string& run_id);
    ~Process();

    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;

    pid_t get_pid() const noexcept;

    bool is_running();
    void stop() noexcept;

private:
    pid_t pid_ = -1;
};
