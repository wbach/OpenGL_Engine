#pragma once
#include <deque>
#include <mutex>

namespace Core
{
template <typename Event>
class EventQueue
{
public:
    using Queue = std::deque<Event>;

    void pushEventToQueue(Event&& event)
    {
        std::lock_guard<std::mutex> lk(mutex);
        queue.push_back(std::move(event));
    }

    void pushEventToFrontQueue(Event&& event)
    {
        std::lock_guard<std::mutex> lk(mutex);
        queue.push_front(std::move(event));
    }

    Queue PopAll()
    {
        std::lock_guard<std::mutex> lock(mutex);

        Queue result;
        result.swap(queue);

        return result;
    }

    bool Empty() const
    {
        std::lock_guard<std::mutex> lk(mutex);
        return queue.empty();
    }

private:
    mutable std::mutex mutex;
    Queue queue;
};
}  // namespace Core
