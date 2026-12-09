//
// Created by AbhishekJalkhare on 09-12-2026.
//
#include "../Copy_Tool_IPC.h"

namespace fs = std::filesystem;
void validate(const Config& cfg)
{
    std::error_code ec; // to use the the error_code overloads of fs methods which does
    // not throw any exception because we will throw our exception with
    // custom msg

    if (cfg.CHUNK_COUNT <= 0 )
        throw std::invalid_argument("chunk_count must be greater than 0.");

    if (cfg.TIMEOUT_SEC <= 0 )
        throw std::invalid_argument("Time_out must be greater than 0.");

    const fs::file_status srcStatus = fs::status(cfg.srcPath, ec);

    if (srcStatus.type() == fs::file_type::not_found)
        throw std::invalid_argument("Source does not exist: " + cfg.srcPath);

    if (ec)   // a real failure, not just "not found"
        throw std::invalid_argument("Cannot access source '" + cfg.srcPath + "': " + ec.message());

    if (!fs::is_regular_file(srcStatus))
        throw std::invalid_argument("Source is not a regular file: " + cfg.srcPath);

    ec.clear();
    const fs::file_status dstStatus = fs::status(cfg.dstnPath, ec);

    if (dstStatus.type() == fs::file_type::not_found)
        return;   // nothing there yet, so nothing more to check

    if (ec)
        throw std::invalid_argument("Cannot access destination '" + cfg.dstnPath + "': " + ec.message());

    if (fs::is_directory(dstStatus))
        throw std::invalid_argument("Destination is a directory: " + cfg.dstnPath);

    ec.clear();

    const bool same = fs::equivalent(cfg.srcPath, cfg.dstnPath, ec);
    if (ec)
        throw std::invalid_argument("Cannot compare source and destination: " + ec.message());
    if (same)
        throw std::invalid_argument("Source and destination are the same file");

    if (!cfg.force)
        throw std::invalid_argument("Destination exists (use -f to overwrite): " + cfg.dstnPath);
}
