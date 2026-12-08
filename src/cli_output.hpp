#pragma once

#include <iostream>

namespace ee_reference::cli
{
// A successful serializer may still have bytes buffered by stdout.
// Preserve existing failures and check delivery before reporting success.
inline int complete_stdout(int status, int output_error = 1)
{
    if (status == 0)
    {
        std::cout.flush();
        if (!std::cout)
        {
            std::cerr << "error: stdout output failed\n";
            status = output_error;
        }
    }
    return status;
}
}
