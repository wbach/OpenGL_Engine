#pragma once
#include <Core/Time/DeltaTime.h>
#include <Types.h>

#include <atomic>
#include <functional>

#include "Threading/Mutex.hpp"

namespace Utils
{
namespace Thread
{
struct Task
{
    std::function<void()> task;
    std::function<void()> callback;
};

class Worker
{
public:
    Worker()
        : processingFirstList_(false)
    {
    }
    Worker(const Worker&) = delete;
    Worker(Worker&&)      = delete;

    void AddTask(std::function<void()> task, std::function<void()> callback);
    void Work(const Core::Time::DeltaTime&);

    uint32 id_;

private:
    std::mutex taskMutex_;
    std::mutex task2Mutex_;
    std::atomic_bool processingFirstList_;
    std::vector<Task> tasks_;
    std::vector<Task> tasks2_;
};
}  // namespace Thread
}  // namespace Utils
