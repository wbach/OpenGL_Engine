
#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "EventQueue.h"

namespace Core
{

namespace Detail
{
template <typename T>
struct FunctionTraits;

// Ordinary function
template <typename R, typename... Args>
struct FunctionTraits<R(Args...)>
{
    static constexpr std::size_t Arity = sizeof...(Args);

    template <std::size_t N>
    using Arg = std::tuple_element_t<N, std::tuple<Args...>>;
};

// Function pointer
template <typename R, typename... Args>
struct FunctionTraits<R (*)(Args...)> : FunctionTraits<R(Args...)>
{
};

// std::function
template <typename R, typename... Args>
struct FunctionTraits<std::function<R(Args...)>> : FunctionTraits<R(Args...)>
{
};

// Const lambda operator()
template <typename C, typename R, typename... Args>
struct FunctionTraits<R (C::*)(Args...) const> : FunctionTraits<R(Args...)>
{
};

// Mutable lambda operator()
template <typename C, typename R, typename... Args>
struct FunctionTraits<R (C::*)(Args...)> : FunctionTraits<R(Args...)>
{
};

// Functors and lambdas
template <typename T>
struct FunctionTraits : FunctionTraits<decltype(&T::operator())>
{
};

template <typename T>
struct IsVariant : std::false_type
{
};

template <typename... Ts>
struct IsVariant<std::variant<Ts...>> : std::true_type
{
};

template <typename T, typename Variant>
struct IsVariantAlternative : std::false_type
{
};

template <typename T, typename... Ts>
struct IsVariantAlternative<T, std::variant<Ts...>> : std::bool_constant<(std::is_same_v<T, Ts> || ...)>
{
};

template <typename T, typename Variant>
struct VariantTypeCount;

template <typename T, typename... Ts>
struct VariantTypeCount<T, std::variant<Ts...>>
    : std::integral_constant<std::size_t, (std::size_t{0} + ... + (std::is_same_v<T, Ts> ? 1 : 0))>
{
};

}  // namespace Detail

template <typename Event>
class EventDispatcher
{
    static_assert(Detail::IsVariant<Event>::value, "EventDispatcher requires std::variant as Event type");

public:
    using ListenerId = std::uint64_t;
    using Callback   = std::function<void(const Event&)>;

    EventDispatcher() = default;

    EventDispatcher(const EventDispatcher&)            = delete;
    EventDispatcher& operator=(const EventDispatcher&) = delete;

    template <typename T, typename F>
    ListenerId Subscribe(F&& callback)
    {
        using SubscribedType = std::decay_t<T>;

        ValidateSubscribedType<SubscribedType>();

        std::function<void(const SubscribedType&)> typedCallback(std::forward<F>(callback));

        Callback wrappedCallback;

        if constexpr (std::is_same_v<SubscribedType, Event>)
        {
            wrappedCallback = [callback = std::move(typedCallback)](const Event& event) { callback(event); };
        }
        else
        {
            wrappedCallback = [callback = std::move(typedCallback)](const Event& event)
            {
                if (const auto* concreteEvent = std::get_if<SubscribedType>(&event))
                {
                    callback(*concreteEvent);
                }
            };
        }

        return RegisterCallback(std::type_index(typeid(SubscribedType)), std::move(wrappedCallback));
    }

    template <typename F>
    ListenerId Subscribe(F&& callback)
    {
        using CallbackType = std::decay_t<F>;
        using Traits       = Detail::FunctionTraits<CallbackType>;

        static_assert(Traits::Arity == 1, "Callback must have exactly one argument");

        using Argument       = typename Traits::template Arg<0>;
        using SubscribedType = std::remove_cv_t<std::remove_reference_t<Argument>>;

        return Subscribe<SubscribedType>(std::forward<F>(callback));
    }

    void Unsubscribe(ListenerId id)
    {
        std::lock_guard<std::mutex> lock(listenersMutex_);

        auto typeIt = listenerTypes_.find(id);

        if (typeIt == listenerTypes_.end())
            return;

        auto listenersIt = listeners_.find(typeIt->second);

        if (listenersIt != listeners_.end())
        {
            listenersIt->second.erase(id);

            if (listenersIt->second.empty())
                listeners_.erase(listenersIt);
        }

        listenerTypes_.erase(typeIt);
    }

    void SendEvent(Event event)
    {
        queue_.Push(std::move(event));
    }

    template <typename T>
    void SendEvent(T&& event)
    {
        using EventType = std::decay_t<T>;

        static_assert(std::is_same_v<EventType, Event> || Detail::IsVariantAlternative<EventType, Event>::value,
                      "Published type must be Event or one of its alternatives");

        if constexpr (std::is_same_v<EventType, Event>)
        {
            queue_.Push(std::forward<T>(event));
        }
        else
        {
            queue_.Push(Event{std::forward<T>(event)});
        }
    }

    auto ProcessEvents()
    {
        auto events = queue_.PopAll();
        for (const auto& event : events)
        {
            std::vector<Callback> callbacks;

            {
                std::lock_guard<std::mutex> lock(listenersMutex_);
                CollectCallbacks(typeid(Event), callbacks);
                std::visit(
                    [this, &callbacks](const auto& concreteEvent)
                    {
                        using T = std::decay_t<decltype(concreteEvent)>;

                        CollectCallbacks(typeid(T), callbacks);
                    },
                    event);
            }
            for (auto& callback : callbacks)
            {
                callback(event);
            }
        }

        return events;
    }

private:
    template <typename T>
    static constexpr void ValidateSubscribedType()
    {
        static_assert(std::is_same_v<T, Event> || Detail::IsVariantAlternative<T, Event>::value,
                      "Subscribed type must be Event or one of its alternatives");

        static_assert(std::is_same_v<T, Event> || Detail::VariantTypeCount<T, Event>::value == 1,
                      "Subscribed type must occur exactly once in Event variant");
    }

    ListenerId RegisterCallback(const std::type_index& type, Callback callback)
    {
        const ListenerId id = nextListenerId_.fetch_add(1, std::memory_order_relaxed);

        std::lock_guard<std::mutex> lock(listenersMutex_);

        listeners_[type].emplace(id, std::move(callback));
        listenerTypes_.emplace(id, type);

        return id;
    }

    void CollectCallbacks(const std::type_index& type, std::vector<Callback>& result) const
    {
        auto it = listeners_.find(type);

        if (it == listeners_.end())
            return;

        for (const auto& [id, callback] : it->second)
        {
            result.push_back(callback);
        }
    }

private:
    EventQueue<Event> queue_;
    std::atomic<ListenerId> nextListenerId_{1};
    mutable std::mutex listenersMutex_;
    std::unordered_map<std::type_index, std::unordered_map<ListenerId, Callback>> listeners_;
    std::unordered_map<ListenerId, std::type_index> listenerTypes_;
};

}  // namespace Core
