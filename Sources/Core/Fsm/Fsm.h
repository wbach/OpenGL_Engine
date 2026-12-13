#pragma once
/*
https://sii.pl/blog/implementing-a-state-machine-in-c17/
https://github.com/AdamsPL/state-machine
*/
#include <deque>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include "Core/Logger/Log.h"
#include "Core/Logger/TypeName.h"

namespace Utils
{
namespace StateMachine
{
namespace Detail
{
// Custom std::variant visitor instead of std::visit.
// std::visit with a large variant (~76 states) causes MinGW to generate
// excessive COFF sections and symbol names, leading to "string table overflow"
// / "file too big" errors during assembly.
// This implementation uses index-based dispatch to reduce generated code
// and avoid MinGW/binutils COFF limitations.

#ifdef FSM_USE_CUSTOM_VISIT
template <typename Variant, typename Visitor, std::size_t... Is>
void visitImpl(Variant&& variant, Visitor&& visitor, std::index_sequence<Is...>)
{
    const auto idx = variant.index();
    if (idx == std::variant_npos)
    {
        throw std::bad_variant_access{};
    }

    ((Is == idx ? (static_cast<void>(std::forward<Visitor>(visitor)(std::get<Is>(std::forward<Variant>(variant)))), true)
                : false) ||
     ...);
}
#endif

template <typename Variant, typename Visitor>
void visit(Variant&& variant, Visitor&& visitor)
{
#ifndef FSM_USE_CUSTOM_VISIT
    std::visit(std::forward<Visitor>(visitor), std::forward<Variant>(variant));
#else
    using V = std::remove_cv_t<std::remove_reference_t<Variant>>;
    visitImpl(std::forward<Variant>(variant), std::forward<Visitor>(visitor), std::make_index_sequence<std::variant_size_v<V>>{});
#endif
}
}  // namespace Detail

template <typename... States>
class Fsm
{
public:
    using StateHandle = std::variant<States*...>;

    Fsm() = default;

    Fsm(const std::string& name, States... states)
        : states(std::move(states)...)
        , name{name}
    {
    }

    Fsm(States... states)
        : states(std::move(states)...)
    {
    }

    template <typename State>
    State& transitionTo()
    {
        rememberPreviousState();

        auto& state = std::get<State>(states);
        setCurrentState(&state);
        return state;
    }

    void backToPrevious()
    {
        if (previousState.empty())
        {
            LOG_ERROR << "[" << name << "] "
                      << "No previous state!";
            return;
        }

        LOG_DEBUG << "[" << name << "] "
                  << "From : " << getCurrentStateName() << " to " << getStateName(previousState.back());
        setCurrentState(previousState.back());
        previousState.pop_back();
    }

    void saveCurrentState()
    {
        LOG_DEBUG << "[" << name << "] "
                  << "Save state : " << getCurrentStateName();
        savedState = currentState;
    }

    void savePreviousState()
    {
        if (previousState.empty())
        {
            LOG_ERROR << "[" << name << "] "
                      << "No previous state!";
            return;
        }

        auto prevState = previousState.back();
        LOG_DEBUG << "[" << name << "] "
                  << "Save state : " << getStateName(prevState);
        savedState = prevState;
    }

    bool returnToSavedState()
    {
        if (not savedState)
        {
            LOG_ERROR << "[" << name << "] "
                      << "No saved state!";
            return false;
        }

        rememberPreviousState();
        setCurrentState(*savedState);
        savedState.reset();
        return true;
    }

    template <typename Event>
    void handle(const Event& event)
    {
        handleBy(event, *this);
    }

    template <typename Visitor>
    void visitState(const StateHandle& state, Visitor&& visitor) const
    {
        Detail::visit(state, std::forward<Visitor>(visitor));
    }

    template <typename Visitor>
    void visitCurrentState(Visitor&& visitor) const
    {
        visitState(currentState, std::forward<Visitor>(visitor));
    }

    template <typename Event, typename Machine>
    void handleBy(const Event& event, Machine& machine)
    {
        //#ifdef NOREALTIME_LOG_ENABLED
        LOG_DEBUG << "[" << name << "] "
                  << "Handle event : " << typeName<Event>();
        //#endif
        auto passEventToState = [&machine, &event](auto statePtr)
        {
            auto action = statePtr->handle(event);
            action.execute(machine, *statePtr, event);
        };
        visitCurrentState(passEventToState);
    }

    template <class... T>
    bool isCurrentStateOfType() const
    {
        return (std::holds_alternative<T*>(currentState) or ...);
    }

    template <class... T>
    bool isPreviousStateOfType() const
    {
        return (std::holds_alternative<T*>(previousState) or ...);
    }

    std::string getCurrentStateName() const
    {
        return getStateName(currentState);
    }

    template <typename State>
    const State& getState() const
    {
        return std::get<State>(states);
    }

    template <typename State>
    State& getState()
    {
        return std::get<State>(states);
    }

    std::string getStateName(const StateHandle& state) const
    {
        std::string result;
        visitState(state, [&result](auto* statePtr) { result = typeName<std::decay_t<decltype(*statePtr)>>(); });
        return result;
    }

private:
    void rememberPreviousState()
    {
        previousState.push_back(currentState);
        if (previousState.size() > 10)
        {
            previousState.pop_front();
        }
    }

    void setCurrentState(const StateHandle& state)
    {
        currentState = state;
    }

public:
    std::tuple<States...> states;

    StateHandle currentState{&std::get<0>(states)};
    std::optional<StateHandle> savedState;
    std::deque<StateHandle> previousState{&std::get<0>(states)};
    std::string name{"noname"};
};

template <typename Context, typename... States>
class FsmWithContext : public Fsm<States...>
{
public:
    using Fsm<States...>::Fsm;
    Context context;
};
}  // namespace StateMachine
}  // namespace Utils
