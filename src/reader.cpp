//
// Created by AbhishekJalkhare on 09-12-2026.
//
#include "../Copy_Tool_IPC.h"

void reader(ControlBlock* control_block,const Config& cfg, Header* header, Chunk* chunks)
{

    struct Done
    {
        ControlBlock* cb;
        ~Done()
        {
            cb->reader_done.store(true, std::memory_order_release);
        }
    } done{control_block};
    try{
        const std::string& srcPath = cfg.srcPath;
        ipc::interprocess_semaphore& empty_slots = header->empty_slots;
        ipc::interprocess_semaphore& filled_slots = header->filled_slots;
        const size_t& chunk_count = header->chunk_count;

        std::ifstream src;
        src.rdbuf()->pubsetbuf(nullptr, 0);   // unbuffered; must be called BEFORE open()
        src.open(srcPath, std::ios::binary);
        if (!src.is_open())
        {
            control_block->abort = true;
            throw std::runtime_error("Unable to open file for reading");
        }
        uint32_t i = 0;
        while (src)
        {
            // empty_slots.wait();
            if (!timed_wait(empty_slots, cfg.TIMEOUT_SEC))
            {
                throw std::runtime_error("Writer took too long..");
            }
            if (control_block->abort.load(std::memory_order_acquire))
            {
                throw std::runtime_error("Aborted by writer program");
            }
            src.read(reinterpret_cast<char*>(chunks[i].data), CHUNK_SIZE);
            chunks[i].bytes_read = src.gcount();
            filled_slots.post();
            i = (i + 1)%chunk_count;
        }
        if (!src.bad() && src.gcount() > 0)
        {
            if (!timed_wait(empty_slots,cfg.TIMEOUT_SEC))
            {
                throw std::runtime_error("Writer took too long..");
            }
            if (control_block->abort.load(std::memory_order_acquire))
            {
                throw std::runtime_error("Aborted by writer program");
            }
            chunks[i].bytes_read = 0;
            filled_slots.post();
        }
        if (src.bad())
        {
            control_block->abort = true;
            throw std::runtime_error("I/O error while reading file");
        }
    }catch (std::exception& e)
    {
        control_block->abort = true;
        header->filled_slots.post();
        throw;
    }

}

void run_reader(Params& params ,const Config& cfg)
{
    auto* control_block = params.control_block;
    reader(control_block,cfg,params.header,params.chunks);
    if (!wait_until ([&](){
        return
        control_block->writer_arrived.load(std::memory_order::acquire) ||
            control_block->abort.load(std::memory_order_acquire);} , cfg.TIMEOUT_SEC))
        throw std::runtime_error("Writer took too long..");
}