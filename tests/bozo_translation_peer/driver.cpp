// Original minimal profile driver; no EE recompiler or PS1 runtime linked.
#include <cstring>
#include <stdexcept>
#include "r3000a.h"

int main(int argc, char **argv)
{
    if (argc < 3 || std::strcmp(argv[1], "--profile") != 0)
    {
        return 2;
    }
    if (std::strcmp(argv[2], "r3000a") == 0)
    {
        return bozo::r3000a::runExecutable(argc - 2, argv + 2);
    }
    if (std::strcmp(argv[2], "r3000a-module") == 0)
    {
        return bozo::r3000a::runModule(argc - 2, argv + 2);
    }
    return 2;
}
