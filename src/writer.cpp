//
// Created by AbhishekJalkhare on 09-12-2026.
//
#include "../Copy_Tool_IPC.h"
void writer(ControlBlock* control_block,const Config& cfg , Header* header, Chunk* chunks)
{
    struct Guard
    {
        Header* header;
        ControlBlock* cb;
        const Config& cfg;
        ~Guard()
        {
            if (wait_until([&]{ return cb->reader_done.load(std::memory_order_acquire); } , cfg.TIMEOUT_SEC))
                header->~Header();
            else
            {
                std::cerr << "Warning: reader did not finish within " << cfg.TIMEOUT_SEC
                          << "s, skipping cleanup of shared header"<<std::endl;
            }
        }
    }guard{header , control_block,cfg};
    try{
        const auto& dstnPath = cfg.dstnPath;
        ipc::interprocess_semaphore& empty_slots = header->empty_slots;
        ipc::interprocess_semaphore& filled_slots = header->filled_slots;
        const size_t& chunk_count = header->chunk_count;
        std::ofstream dst;
        dst.rdbuf()->pubsetbuf(nullptr, 0);   // unbuffered; must be called BEFORE open()
        dst.open(dstnPath, std::ios::binary);
        if (!dst.is_open())
        {
            throw std::runtime_error("Unable to open file for writing: " + dstnPath);
        }
        uint32_t i = 0;
        while (dst)
        {
            // filled_slots.wait();
            if (!timed_wait(filled_slots , cfg.TIMEOUT_SEC))
            {
                throw std::runtime_error("Reader took too long..");
            }
            if (control_block->abort.load(std::memory_order::acquire))
            {
                throw std::runtime_error("Aborted by reading program");
            }
            if (chunks[i].bytes_read == 0)
            {
                empty_slots.post();
                break;
            }
            dst.write(reinterpret_cast<char*>(chunks[i].data), chunks[i].bytes_read);
            empty_slots.post();
            i = (i + 1)%chunk_count;
        }
        if (dst.bad())
        {
            throw std::runtime_error("I/O error while reading file");
        }
        dst.flush();
        if (!dst)
        {
            throw std::runtime_error("failed to flush the file");
        }
    }catch (std::exception& e)
    {
        control_block->abort.store(true, std::memory_order_release);
        header->empty_slots.post();
        throw;
    }
}

void run_writer(Params& params ,const Config& cfg)
{
    auto* control_block = params.control_block;
    if (control_block->path_hash != hash_paths(cfg.srcPath, cfg.dstnPath))
    {
        throw std::runtime_error("Another pair still running ....");

    }
    if (control_block->writer_arrived.exchange(true)) // returns the old val stored
        // in writer arrived , and store true
    {
        throw std::runtime_error("Another process running...");
    }
    writer(control_block ,cfg ,params.header,params.chunks);
}