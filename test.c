//#define TOML_IMPLEMENTATION
#include "toml.h"
#include "stdlib.h"

int main(const int argc, const char* const argv[])
{
    FILE* out = fopen("out.toml", "w+");
    FILE* f = fopen("test.toml", "r");
    toml_section file = toml_file_open(f);

    toml_section_save(&file, out, NULL);

    toml_section_dispose(&file);
    fclose(f);
    fclose(out);
    return 0;
}
