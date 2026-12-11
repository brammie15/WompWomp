#ifndef DELETIONQUEUE_H
#define DELETIONQUEUE_H

#include <cstdint>
#include <deque>
#include <functional>

namespace womp {
    class DeletionQueue {
    public:
        void push(std::uint64_t retiredInFrame, std::function<void()>&& deleter);

        void flush(std::uint64_t lastCompletedFrame);
        void flushAll();

        [[nodiscard]] std::size_t size() const { return m_entries.size(); }

    private:
        struct Entry {
            std::uint64_t frame;
            std::function<void()> deleter;
        };
        std::deque<Entry> m_entries;
    };
}

#endif //DELETIONQUEUE_H
