//
// Created by AbhishekJalkhare on 09-12-2026.
//
#include <chrono>
#include <thread>

#include "../Copy_Tool_IPC.h"

size_t alignup(const size_t size  , const size_t alignment)
{
    return ((size+alignment-1) & ~(alignment-1));
}

size_t mem_size(const Config& config)
{
    const size_t header_offset =   alignup(sizeof(ControlBlock),alignof(Header));
    const size_t chunk_offset = alignup(sizeof(Header),alignof(Chunk));
    return header_offset + chunk_offset + (config.CHUNK_COUNT * sizeof(Chunk));
}

bool wait_until(const std::function<bool()>& done , uint32_t TIMEOUT_SEC)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(TIMEOUT_SEC);
    while (!done())
    {
        if (std::chrono::steady_clock::now() >= deadline) return false;
        std::this_thread::yield();
    }
    return true;
}

bool timed_wait(ipc::interprocess_semaphore& s ,uint32_t TIMEOUT_SEC)
{
    const auto deadline = std::chrono::system_clock::now()
                         + std::chrono::seconds(TIMEOUT_SEC);
    return s.timed_wait(deadline);
}

size_t hash_paths(const std::string& src , const std::string& dstn)
{
    return std::hash<std::string>{}(src + dstn);
}
