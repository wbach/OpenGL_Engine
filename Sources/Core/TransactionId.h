#pragma once
#include <atomic>
#include <cstdint>

using TransactionId                          = uint64_t;
constexpr TransactionId InvalidTransactionId = 0;

class TransactionIdPool
{
public:
    static TransactionId Generate()
    {
        TransactionId id = NextTransactionId.fetch_add(1, std::memory_order_relaxed) + 1;

        if (id == 0)
            id = NextTransactionId.fetch_add(1, std::memory_order_relaxed) + 1;

        return id;
    }

private:
    static inline std::atomic<TransactionId> NextTransactionId = 0;
};
