#include "capture.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>

namespace c = bozo::capture;

void sample(const char* path)
{
    std::ifstream in(path,std::ios::binary);
    if (!in)
    {
        std::cout << "{\"io_error\":true}\n";
        return;
    }
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)),{});
    c::Sample s;
    std::string error;
    const bool ok=c::parseSample(std::move(data),s,error);
    std::cout << "{\"parsed\":" << (ok?"true":"false")
        << ",\"diagnostic\":" << (!error.empty()?"true":"false");
    if (ok)
    {
        std::cout << ",\"function\":" << s.function
            << ",\"index\":" << s.index << ",\"call_index\":" << s.callIndex
            << ",\"entry_word\":" << s.entry[8]
            << ",\"exit_word\":" << s.exit[8]
            << ",\"entry_runs\":" << s.entryRuns.size()
            << ",\"exit_runs\":" << s.exitRuns.size()
            << ",\"calls\":[";
        bool first=true;
        for (const auto& call:s.outcalls)
        {
            if (!first)
            {
                std::cout << ',';
            }
            first=false;
            std::cout << "{\"kind\":" << unsigned(call.kind)
                << ",\"size\":" << unsigned(call.size)
                << ",\"target\":" << call.target
                << ",\"arguments\":[";
            for (std::size_t i=0u;i<4u;++i)
            {
                if (i!=0u)
                {
                    std::cout << ',';
                }
                std::cout << call.value[i];
            }
            std::cout << "],\"words\":[";
            bool first_word=true;
            for (const auto& [index,value]:call.words)
            {
                if (!first_word)
                {
                    std::cout << ',';
                }
                first_word=false;
                std::cout << '[' << index << ',' << value << ']';
            }
            std::cout << "],\"runs\":[";
            bool first_run=true;
            for (const auto& run:call.runs)
            {
                if (!first_run)
                {
                    std::cout << ',';
                }
                first_run=false;
                std::cout << "{\"address\":" << run.address
                    << ",\"bytes\":[";
                for (std::uint32_t j=0u;j<run.length;++j)
                {
                    if (j!=0u)
                    {
                        std::cout << ',';
                    }
                    std::cout << unsigned(run.data[j]);
                }
                std::cout << "]}";
            }
            std::cout << "]}";
        }
        std::cout << ']';
    }
    std::cout << "}\n";
}

void capture(const char* path)
{
    c::Reader reader;
    const bool opened=reader.open(path);
    std::cout << "{\"opened\":" << (opened?"true":"false")
        << ",\"chunks\":[";
    bool first=true,seen_end=false;
    if (opened)
    {
        c::Chunk chunk;
        for (unsigned i=0u;i<16u && reader.next(chunk);++i)
        {
            if (!first)
            {
                std::cout << ',';
            }
            first=false;
            const std::string_view tag(chunk.tag,4);
            seen_end=seen_end || tag=="END ";
            // Only original fixtures with ASCII tags enter this adapter.
            std::cout << "{\"tag\":\"" << tag << "\",\"size\":" << chunk.data.size() << '}';
        }
    }
    std::cout << "],\"end_seen\":" << (seen_end?"true":"false")
        << ",\"diagnostic\":" << (!reader.error().empty()?"true":"false") << "}\n";
}

int main(int argc,char** argv)
{
    if (argc!=3)
    {
        return 2;
    }
    if (std::string_view(argv[1])=="sample")
    {
        sample(argv[2]);
    }
    else if (std::string_view(argv[1])=="capture")
    {
        capture(argv[2]);
    }
    else
    {
        return 2;
    }
    return 0;
}
