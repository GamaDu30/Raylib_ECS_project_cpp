#pragma once

#include <functional>
#include <vector>

class EventSet
{
    std::vector<std::function<void()>> m_disconnectActions;

public:
    EventSet() = default;
    EventSet(const EventSet &) = delete;
    EventSet &operator=(const EventSet &) = delete;
    ~EventSet();

    // Disconnect actions must not throw, since they can run during destruction.
    void Add(std::function<void()> disconnect);
    void DisconnectAll() noexcept;
};
