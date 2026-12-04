#include "DeletionQueue.h"

#include <cassert>

void womp::DeletionQueue::push(std::uint64_t retiredInFrame, std::function<void()>&& deleter) {
    assert(m_entries.empty() || m_entries.back().frame <= retiredInFrame);
    m_entries.push_back(Entry{retiredInFrame, std::move(deleter)});
}

void womp::DeletionQueue::flush(std::uint64_t lastCompletedFrame) {
    while (!m_entries.empty() && m_entries.front().frame <= lastCompletedFrame) {
        auto deleter = std::move(m_entries.front().deleter);
        m_entries.pop_front();
        deleter();
    }
}

void womp::DeletionQueue::flushAll() {
    while (!m_entries.empty()) {
        auto deleter = std::move(m_entries.front().deleter);
        m_entries.pop_front();
        deleter();
    }
}
