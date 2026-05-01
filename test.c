#define TOML_IMPLEMENTATION
#include "toml.h"

int main(const int argc, const char* const argv[])
{
    FILE* out = fopen("out.log", "w+");
    FILE* f = fopen("test.toml", "r");
    toml_section file = toml_file_open(f);
    toml_property_save(toml_section_get(&file, "test"), out);
    toml_section_save(toml_section_get_section(&file, "section"), out, NULL);
    toml_section_dispose(&file);
    fclose(f);
    fclose(out);
    return 0;
}
