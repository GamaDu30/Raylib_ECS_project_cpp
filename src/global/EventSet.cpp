#include "global/EventSet.hpp"

#include <utility>

EventSet::~EventSet()
{
    DisconnectAll();
}

void EventSet::Add(std::function<void()> disconnect)
{
    if (disconnect)
    {
        m_disconnectActions.push_back(std::move(disconnect));
    }
}

void EventSet::DisconnectAll() noexcept
{
    auto actions = std::exchange(m_disconnectActions, {});
    for (const auto &disconnect : actions)
    {
        disconnect();
    }
}
