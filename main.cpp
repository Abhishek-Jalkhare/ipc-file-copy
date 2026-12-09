#include "Copy_Tool_IPC.h"
// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.

int main(int argc, char* argv[])
{
    try
    {
        const auto optional_cfg =  parse(argc , argv);
        if (!optional_cfg)
        {
            return 0;
        }

        const auto cfg = optional_cfg.value();
        validate(cfg);
        SharedMemory shared("shm",cfg);
        Params params = shared.params();
        bool isreader = false;
        intialise_shared_memory(params, cfg,isreader);

        if (isreader)
        {
            run_reader(params, cfg);
        }
        else
        {
            run_writer(params, cfg );
        }
    }
    catch (ipc::interprocess_exception& ex)
    {
        std::cerr<<"Interprocess Exception: "<<ex.what();
        return 1;
    }
    catch (std::exception& ex)
    {
        std::cerr<<"Runtime Error: "<<ex.what()<<std::endl;
        return 1;
    }
    catch (...)
    {
        std::cerr<<"Unknown exception: "<<std::endl;
        return 1;
    }
    return 0;
}