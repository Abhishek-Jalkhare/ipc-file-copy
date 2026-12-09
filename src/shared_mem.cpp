//
// Created by AbhishekJalkhare on 09-12-2026.
//
#include "../Copy_Tool_IPC.h"
SharedMemory::SharedMemory(const char* name , const Config& cfg)
    : shm_(ipc::open_or_create, name, ipc::read_write, mem_size(cfg)),
      region_(shm_, ipc::read_write)
{
    std::cout << "shared memory allocated" << std::endl;
}

SharedMemory::~SharedMemory()
{
    std::cout << "shared memory deallocated" << std::endl;
}

Params SharedMemory::params() const
{
    auto* base = static_cast<char*>(region_.get_address());
    const size_t header_offset = alignup(sizeof(ControlBlock), alignof(Header));
    const size_t chunk_offset  = alignup(sizeof(Header), alignof(Chunk));
    return Params{
        reinterpret_cast<ControlBlock*>(base),
        reinterpret_cast<Header*>(base + header_offset),
        reinterpret_cast<Chunk*>(base + chunk_offset + header_offset)};
}

void intialise_shared_memory(Params& params ,const Config& cfg , bool& isreader)
{
    uint32_t expected = 0;
    constexpr uint32_t INITIALIZING = 1;
    constexpr uint32_t READY = 2;
    auto* control_block = params.control_block;
    auto* header = params.header;
    auto* chunks = params.chunks;
    if (control_block->flag.compare_exchange_strong(expected,INITIALIZING)) // first thread
    {
        control_block->abort.store(false, std::memory_order_relaxed);
        new(header) Header{ipc::interprocess_semaphore{cfg.CHUNK_COUNT},
            ipc::interprocess_semaphore{0}, cfg.CHUNK_COUNT };
        for (int i = 0; i < cfg.CHUNK_COUNT; i++)
        {
            new (chunks + i) Chunk{};
        }
        control_block->path_hash = hash_paths(cfg.srcPath , cfg.dstnPath);
        control_block->flag.store(READY , std::memory_order_release);
        isreader = true;
    }
    // replacing spin lock
    if (!wait_until([&]
    {
        return control_block->flag.load(std::memory_order_acquire) == READY;
    } , cfg.TIMEOUT_SEC))
        throw std::runtime_error("Timeout: shared memory initialisation took too long...");
}
