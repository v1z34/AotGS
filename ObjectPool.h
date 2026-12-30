#pragma once
#include <cstddef>

template <typename T, std::size_t CAP>
class ObjectPool
{
public:
    ObjectPool()
    {
        for (std::size_t i = 0; i < CAP; ++i)
            alive_[i] = 0;
    }

    T* Allocate()
    {
        for (std::size_t i = 0; i < CAP; ++i)
        {
            if (!alive_[i])
            {
                alive_[i] = 1;
                items_[i] = T();
                return &items_[i];
            }
        }
        return 0;
    }

    void Release(T* p)
    {
        if (!p) return;
        std::size_t idx = (std::size_t)(p - &items_[0]);
        if (idx < CAP) alive_[idx] = 0;
    }

    void ReleaseAt(std::size_t idx)
    {
        if (idx < CAP) alive_[idx] = 0;
    }

    T&       operator[](std::size_t i)       { return items_[i]; }
    const T& operator[](std::size_t i) const { return items_[i]; }

    bool IsAlive(std::size_t i) const { return alive_[i] != 0; }
    std::size_t Capacity() const { return CAP; }

private:
    T items_[CAP];
    unsigned char alive_[CAP];
};