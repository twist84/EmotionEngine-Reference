#include "replay.h"
#include "original_functions.h"

#include <fstream>
#include <iostream>
#include <iterator>

namespace c=bozo::capture;
namespace r=bozo::replay;

int main(int argc,char** argv)
{
    if (argc<2 || argc>4)
    {
        return 2;
    }
    r::Replayer replayer(original_function_table,original_function_count,{{0x100100u,c::kStub},{0x100108u,c::kStub}});
    replayer.cycleBudget=1000u;
    for (int index=1;index<argc;++index)
    {
        std::ifstream input(argv[index],std::ios::binary);
        if (!input)
        {
            return 3;
        }
        std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(input)),{});
        std::string error;
        if (!replayer.chainEntry(data,error))
        {
            std::cerr << error << '\n';
            return 4;
        }
        c::Sample sample;
        if (!c::parseSample(std::move(data),sample,error))
        {
            std::cerr << error << '\n';
            return 5;
        }
        const auto result=replayer.run(sample,false);
        std::cout << "{\"status\":" << result.status
            << ",\"v0\":" << result.got[8]
            << ",\"want_v0\":" << result.want[8]
            << ",\"differing_bytes\":" << result.differingBytes
            << ",\"calls_used\":" << result.outcallsUsed
            << ",\"cycles\":" << result.cycles
            << ",\"notes\":" << result.notes.size()
            << ",\"words\":[";
        bool first=true;
        for (const auto word:result.words)
        {
            if (!first)
            {
                std::cout << ',';
            }
            first=false;
            std::cout << word;
        }
        std::cout << "]}\n";
    }
    return 0;
}
