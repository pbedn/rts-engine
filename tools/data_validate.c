/*
    Data validation CLI.

    Usage:
      ./build/data_validate [data_dir]

    Exit code:
      0 -> data valid
      1 -> data invalid or load failure
*/

#include <stdio.h>

#include "../src/data/data_runtime.h"

int main(int argc, char **argv)
{
    const char *data_dir = "data";
    if (argc >= 2)
    {
        data_dir = argv[1];
    }

    char error[256] = {0};
    if (!DataRuntime_LoadFromDirectory(data_dir, error, (int)sizeof(error)))
    {
        fprintf(stderr, "Data validation failed: %s\n", error);
        return 1;
    }

    printf("Data validation OK (%s)\n", data_dir);
    return 0;
}
