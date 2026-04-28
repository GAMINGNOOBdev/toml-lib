#define TOML_IMPLEMENTATION
#include "toml.h"

int main(const int argc, const char* const argv[])
{
    FILE* f = fopen("test.toml", "r");
    toml_section_t file = toml_file_open(f);
    toml_property_save(toml_section_get(&file, "test"), stdout);
    toml_section_save(toml_section_get_section(&file, "section"), stdout, NULL);
    toml_section_dispose(&file);
    fclose(f);
    return 0;
}
