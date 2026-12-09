//
// Created by AbhishekJalkhare on 09-12-2026.
//

#include <boost/program_options.hpp>
#include "../Copy_Tool_IPC.h"
#include <iostream>
#include <optional>
#include <string>

namespace po = boost::program_options;

std::optional<Config> parse(int argc, char* argv[])
{
    po::options_description visible_options("Options Description");
    visible_options.add_options()
        ("help,h", "Display the help message")
        ("chunk_count,c", po::value<uint32_t>()->default_value(12),
        "Number of chunks")
        ("timeout,t", po::value<uint32_t>()->default_value(10),"timeout in seconds");
       // ("force,f", po::bool_switch(), "if used replace the content of destination file if present");

    po::options_description hidden_options("Hidden Options");
    hidden_options.add_options()
        ("src", po::value<std::string>()->required(), "src file name")
        ("dst", po::value<std::string>()->required(), "dst file name");

    po::options_description all_options("All Options");
    all_options.add(visible_options).add(hidden_options);

    po::positional_options_description pos;
    pos.add("src", 1);
    pos.add("dst", 1);
    po::variables_map vm;

    po::store(po::command_line_parser(argc, argv)
        .options(all_options)
        .positional(pos)
        .run(), vm);

    if (vm.count("help"))
    {
        std::cout << visible_options << std::endl;
        return std::nullopt;
    }

    po::notify(vm);

    return Config{
        vm["chunk_count"].as<uint32_t>(),
        vm["timeout"].as<uint32_t>(),
        vm["src"].as<std::string>(),
        vm["dst"].as<std::string>(),
      //  vm["force"].as<bool>()
    };
}