//
// Created by AbhishekJalkhare on 07-12-2026.
//
#pragma once

#pragma once
#include <atomic>
#include <functional>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <stdexcept>
#include <system_error>
#include <boost/container/string.hpp>
#include <boost/interprocess/sync/interprocess_semaphore.hpp>
#include <boost/interprocess/windows_shared_memory.hpp>
#include <boost/interprocess/mapped_region.hpp>
#include <optional>
#include <cstdint>
#include <string>
constexpr std::size_t CHUNK_SIZE = 64;

namespace ipc = boost::interprocess;

struct Config
{
    uint32_t CHUNK_COUNT ;
    uint32_t TIMEOUT_SEC ;
    std::string srcPath ;
    std::string dstnPath ;
};

struct ControlBlock
{
    std::atomic<uint32_t> flag{};
    std::atomic<bool> abort{false};
    std::atomic<bool> reader_done{false}; // to signal writer that reader completed it can destroy
    std::atomic<bool> writer_arrived{false};// if file size too small reader write in buffer and exits amd shm destroyed
    size_t path_hash{};
};

struct alignas(64) Header
{
    ipc::interprocess_semaphore empty_slots;
    ipc::interprocess_semaphore filled_slots;
    size_t chunk_count;
};

struct alignas(64) Chunk
{
    char data[CHUNK_SIZE];
    std::streamsize bytes_read{0};
};

struct Params
{
    ControlBlock* control_block;
    Header* header;
    Chunk* chunks;
};


size_t alignup(const size_t size  , const size_t alignment);

size_t mem_size(const Config& cfg);

bool wait_until(const std::function<bool()>& done ,uint32_t TIMEOUT_SEC);

bool timed_wait(ipc::interprocess_semaphore& s ,uint32_t TIMEOUT_SEC);

size_t hash_paths(const std::string& src , const std::string& dstn);

class SharedMemory
{
public:
    explicit SharedMemory(const char* name, const Config& cfg);
    ~SharedMemory();
    Params params() const;
private:
    ipc::windows_shared_memory shm_;
    ipc::mapped_region region_;
};

std::optional<Config> parse(int argc, char* argv[]);

void validate(const Config& cfg);

void intialise_shared_memory(Params& params, const Config& cfg, bool& isreader);

void run_reader(Params& params,const Config& cfg);

void run_writer(Params& params ,const Config& cfg);