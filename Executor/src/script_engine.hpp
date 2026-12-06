#pragma once
#include <string>
#include <atomic>
#include <thread>
#include <cstdint>

class ScriptEngine {
public:
    void start(uintptr_t base);
    void stop();
    void enqueue(const std::string& line);
    bool running() const { return running_.load(); }

private:
    void loop();
    void executeLine(const std::string& line);

    std::atomic<bool> running_{false};
    std::thread thread_;
    uintptr_t base_ = 0;
};
