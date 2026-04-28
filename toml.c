#include "toml.h"

#include <memory.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

//////////////////////////
///                    ///
///   util functions   ///
///                    ///
//////////////////////////

// free a block of memory IF not null
#define safefree(block) if(block) free((void*)block)

// modifies the given `src` string (no realloc)
static void strtrim(char* src)
{
    if (src == NULL)
        return;

    int len = strlen(src);
    uint8_t index = 0;
    for (int i = 0; i < len; i++)
    {
        index = !isspace(src[i]) ? 1 : index;
        if (index)
            break;
    }

    if (!index)
    {
        src[0] = 0;
        return;
    }

    int begin_index = 0;
    int end_index = 0;

    for (begin_index = 0; begin_index < len; begin_index++)
    {
        if (!isspace(src[begin_index]))
            break;
    }
    for (end_index = len-1; end_index > 0; end_index--)
    {
        if (!isspace(src[end_index]))
            break;
    }

    if (begin_index == 0 && end_index == len-1)
        return;

    if (end_index == 0 && begin_index == len)
    {
        src[0] = 0;
        return;
    }

    len = end_index - begin_index + 1;
    memmove(src, &src[begin_index], len);
    src[len] = 0;
}

int is_bool(const char* str)
{
    if (strcmp(str, "True") == 0 || strcmp(str, "true") == 0 ||
        strcmp(str, "False") == 0 || strcmp(str, "false") == 0)
        return 1;

    return 0;
}

int is_integer(const char* str)
{
    size_t index = 0;
    char chr = str[index];
    size_t length = strlen(str);
    if (chr == '+' || chr == '-')
        index++;

    for (; index < length; index++)
    {
        chr = str[index];

        if (chr < '0' || chr > '9')
            return 0;
    }

    return 1;
}

int is_float(const char* str)
{
    size_t index = 0;
    char chr = str[index];
    size_t length = strlen(str);
    if (chr == '+' || chr == '-')
        index++;

    uint8_t hasDot = 0;

    for (; index < length; index++)
    {
        chr = str[index];

        if (chr == '.')
        {
            if (hasDot)
                return 0;

            hasDot = 1;
            continue;
        }

        if (chr < '0' || chr > '9')
            return 0;
    }

    return 1;
}

int toml_estimate_value_type(const char* value)
{
    size_t valueLen = strlen(value);
    if (value == NULL || valueLen == 0)
        return TOML_PROPERTY_VALUE_TYPE_UNKNOWN;

    if (is_bool(value))
        return TOML_PROPERTY_VALUE_TYPE_BOOL;

    if (is_integer(value))
        return TOML_PROPERTY_VALUE_TYPE_INT;

    if (is_float(value))
        return TOML_PROPERTY_VALUE_TYPE_FLOAT;

    if (value[0] == '[' && value[valueLen-1] == ']')
        return TOML_PROPERTY_VALUE_TYPE_ARRAY;

    if ((value[0] == '\'' || value[0] == '"') && (value[valueLen-1] == '\'' || value[valueLen-1] == '"'))
        return TOML_PROPERTY_VALUE_TYPE_STRING;

    return TOML_PROPERTY_VALUE_TYPE_STRING;
}

const char* toml_property_value_type_as_string(int type)
{
    if (type == TOML_PROPERTY_VALUE_TYPE_STRING)
        return "STRING";

    if (type == TOML_PROPERTY_VALUE_TYPE_FLOAT)
        return "FLOAT";

    if (type == TOML_PROPERTY_VALUE_TYPE_BOOL)
        return "BOOL";

    if (type == TOML_PROPERTY_VALUE_TYPE_INT)
        return "INT";

    if (type == TOML_PROPERTY_VALUE_TYPE_ARRAY)
        return "ARRAY";

    return "UNKNOWN";
}

/////////////////////////
///                   ///
///   toml property   ///
///                   ///
/////////////////////////

void toml_property_dispose(toml_property_t* property)
{
    if (property == NULL)
        return;

    safefree((void*)property->name);

    for (int i = 0; i < property->arrayLength; i++)
        toml_property_dispose(&property->value.arrayValue[i]);

    if (property->type == TOML_PROPERTY_VALUE_TYPE_STRING || property->type == TOML_PROPERTY_VALUE_TYPE_UNKNOWN)
        safefree((void*)property->value.stringValue);

    if (property->type == TOML_PROPERTY_VALUE_TYPE_ARRAY)
        safefree((void*)property->value.arrayValue);

    memset(property, 0, sizeof(toml_property_t));
}

toml_property_t toml_property_duplicate(toml_property_t* property)
{
    toml_property_t result = TOML_PROPERTY_EMPTY;
    if (property == NULL)
        return result;

    if (property->name)
        result.name = strdup(property->name);
    result.arrayLength = property->arrayLength;
    result.type = property->type;
    result.parent = property->parent;
    result.value = property->value;

    if (result.type == TOML_PROPERTY_VALUE_TYPE_ARRAY)
    {
        result.value.arrayValue = (toml_property_t*)malloc(sizeof(toml_property_t)*result.arrayLength);
        for (int i = 0; i < result.arrayLength; i++)
            result.value.arrayValue[i] = toml_property_duplicate(&property->value.arrayValue[i]);
        return result;
    }

    if (result.type == TOML_PROPERTY_VALUE_TYPE_UNKNOWN || result.type == TOML_PROPERTY_VALUE_TYPE_STRING)
    {
        result.value.stringValue = strdup(result.value.stringValue);
        return result;
    }

    return result;
}

const char* toml_property_get_full_name(toml_property_t* property)
{
    if (property == NULL)
        return NULL;

    if (property->parent == NULL)
        return strdup(property->name);

    char* parentSectionName = (char*)toml_section_get_full_name(property->parent);
    char* parent = strdup(parentSectionName);
    parent = (char*)realloc(parent, strlen(parent) + strlen(property->name) + 2);
    free(parentSectionName);
    strcat(parent, ".");
    strcat(parent, property->name);
    return parent;
}

void toml_property_array_add(toml_property_t* property, toml_property_t* other)
{
    if (property == NULL || other == NULL)
        return;

    if (property->type != TOML_PROPERTY_VALUE_TYPE_ARRAY)
        return;

    property->arrayLength++;
    property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
    property->value.arrayValue[property->arrayLength-1] = toml_property_duplicate(other);
}

void toml_property_array_insert_at(toml_property_t* property, int index, toml_property_t* other)
{
    if (property == NULL || index < 0 || other == NULL)
        return;

    if (property->type != TOML_PROPERTY_VALUE_TYPE_ARRAY)
        return;

    if ((property->arrayLength == 0 && index == 0) || index == -1)
    {
        toml_property_array_add(property, other);
        return;
    }

    if (index >= property->arrayLength)
        return;

    property->arrayLength++;
    property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
    memmove(&property->value.arrayValue[index+1], &property->value.arrayValue[index], sizeof(toml_property_t)*(property->arrayLength-index-1));
    property->value.arrayValue[index] = toml_property_duplicate(other);
}

void toml_property_array_remove(toml_property_t* property, int index)
{
    if (property == NULL)
        return;

    if (property->type != TOML_PROPERTY_VALUE_TYPE_ARRAY)
        return;

    if (property->arrayLength == 0)
        return;

    if (index == -1 || index == property->arrayLength-1)
    {
        toml_property_dispose(&property->value.arrayValue[property->arrayLength-1]);
        property->arrayLength--;
        property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
        return;
    }
    else if (index == 0)
    {
        toml_property_t tmp = property->value.arrayValue[0];
        toml_property_dispose(&tmp);
        memmove(property->value.arrayValue, &property->value.arrayValue[1], sizeof(toml_property_t)*property->arrayLength-1);
        property->arrayLength--;
        property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
        return;
    }
    else if (index >= property->arrayLength)
        return;

    toml_property_t tmp = property->value.arrayValue[index];
    toml_property_dispose(&tmp);
    memmove(&property->value.arrayValue[index], &property->value.arrayValue[index+1], sizeof(toml_property_t)*(property->arrayLength-index-1));
    property->arrayLength--;
    property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
}

void toml_property_set_value_from_string(toml_property_t* property, const char* string)
{
    if (property == NULL || string == NULL)
        return;

    char* value = strdup(string);
    char* valueog = value; // in case we modify it if the `value` pointer
    strtrim(value);
    property->type = toml_estimate_value_type(value);
    char* tmp;
    switch (property->type)
    {
    case TOML_PROPERTY_VALUE_TYPE_INT:
    {
        property->value.intValue = strtol(value, &tmp, 10);
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_FLOAT:
    {
        property->value.floatValue = strtof(value, &tmp);
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_BOOL:
    {
        property->value.boolValue = 0;
        if (strcmp(value, "true") == 0 || strcmp(value, "True") == 0)
            property->value.boolValue = 1;
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_ARRAY:
    {
        if (value[0] == '[')
            value++;
        strtrim(value);
        size_t valueLen = strlen(value);
        if (value[valueLen-1] == ']')
            value[valueLen-1] = 0;
        strtrim(value);

        char* value2 = strchr(value, ',');
        if (!value2)
        {
            if (strlen(value) == 0)
                break;
            property->arrayLength++;
            property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
            toml_property_t tmp = TOML_PROPERTY_EMPTY;
            toml_property_set_value_from_string(&tmp, value);
            memcpy(&property->value.arrayValue[property->arrayLength-1], &tmp, sizeof(toml_property_t));
        }
        else
        {
            value2[0] = 0;
            value2++;
            property->arrayLength++;
            property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
            toml_property_t tmp = TOML_PROPERTY_EMPTY;
            toml_property_set_value_from_string(&tmp, value);
            memcpy(&property->value.arrayValue[property->arrayLength-1], &tmp, sizeof(toml_property_t));
            for (;;)
            {
                char* value3 = strchr(value2, ',');
                if (value3 == NULL)
                    break;
                value3[0] = 0;
                value3++;
                property->arrayLength++;
                property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
                tmp = TOML_PROPERTY_EMPTY;
                toml_property_set_value_from_string(&tmp, value2);
                memcpy(&property->value.arrayValue[property->arrayLength-1], &tmp, sizeof(toml_property_t));
                value2 = value3;
            }

            property->arrayLength++;
            property->value.arrayValue = (toml_property_t*)realloc(property->value.arrayValue, sizeof(toml_property_t)*property->arrayLength);
            tmp = TOML_PROPERTY_EMPTY;
            toml_property_set_value_from_string(&tmp, value2);
            memcpy(&property->value.arrayValue[property->arrayLength-1], &tmp, sizeof(toml_property_t));
        }
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_UNKNOWN:
    case TOML_PROPERTY_VALUE_TYPE_STRING:
    {
        if (value[0] == '\'' || value[0] == '"')
            value++;
        size_t valueLen = strlen(value);
        if (value[valueLen-1] == '\'' || value[valueLen-1] == '"')
            value[valueLen-1] = 0;

        property->value.stringValue = strdup(value);
        break;
    }
    }
    free((void*)valueog);
}

void toml_property_set_string(toml_property_t* property, const char* value)
{
    if (property == NULL)
        return;
    toml_property_dispose(property);

    property->arrayLength = 0;
    property->type = TOML_PROPERTY_VALUE_TYPE_STRING;
    if (value == NULL)
    {
        property->value.stringValue = NULL;
        return;
    }

    property->value.stringValue = strdup(value);
}

void toml_property_set_float(toml_property_t* property, float value)
{
    if (property == NULL)
        return;
    toml_property_dispose(property);

    property->arrayLength = 0;
    property->type = TOML_PROPERTY_VALUE_TYPE_FLOAT;
    property->value.floatValue = value;
}

void toml_property_set_bool(toml_property_t* property, uint8_t value)
{
    if (property == NULL)
        return;
    toml_property_dispose(property);

    property->arrayLength = 0;
    property->type = TOML_PROPERTY_VALUE_TYPE_BOOL;
    property->value.boolValue = value;
}

void toml_property_set_int(toml_property_t* property, int value)
{
    if (property == NULL)
        return;
    toml_property_dispose(property);

    property->arrayLength = 0;
    property->type = TOML_PROPERTY_VALUE_TYPE_INT;
    property->value.intValue = value;
}

void toml_property_set_array(toml_property_t* property, int len, toml_property_t array[])
{
    if (property == NULL)
        return;
    toml_property_dispose(property);

    property->arrayLength = len;
    property->type = TOML_PROPERTY_VALUE_TYPE_ARRAY;
    property->value.arrayValue = (toml_property_t*)malloc(sizeof(toml_property_t)*len);
    for (int i = 0; i < len; i++)
        property->value.arrayValue[i] = toml_property_duplicate(&array[i]);
}

void toml_property_save_value(toml_property_t* property, FILE* file)
{
    if (property == NULL || file == NULL)
        return;

    switch (property->type)
    {
    case TOML_PROPERTY_VALUE_TYPE_INT:
    {
        fprintf(file, "%d", property->value.intValue);
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_FLOAT:
    {
        fprintf(file, "%f", property->value.floatValue);
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_BOOL:
    {
        fprintf(file, "%s", property->value.boolValue ? "true" : "false");
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_ARRAY:
    {
        fprintf(file, "[ ");
        for (int i = 0; i < property->arrayLength; i++)
        {
            toml_property_t* tmp = &property->value.arrayValue[i];
            toml_property_save_value(tmp, file);
            if (i != property->arrayLength - 1)
                fprintf(file, ", ");
        }
        fprintf(file, " ]");
        break;
    }

    case TOML_PROPERTY_VALUE_TYPE_UNKNOWN:
    case TOML_PROPERTY_VALUE_TYPE_STRING:
    {
        if (property->value.stringValue == NULL || strlen(property->value.stringValue) < 1)
            fprintf(file, "''");
        else
            fprintf(file, "'%s'", property->value.stringValue);
        break;
    }
    }
}

void toml_property_save(toml_property_t* property, FILE* file)
{
    if (property == NULL || file == NULL)
        return;

    fprintf(file, "%s = ", property->name);
    toml_property_save_value(property, file);
    fprintf(file, "\n");
    fflush(file);
}

int toml_property_cmp(toml_property_t* a, toml_property_t* b)
{
    if (a == NULL || b == NULL)
        return -1;

    if (a->type != b->type)
        return 1;

    return strcmp(a->name, b->name);
}

////////////////////////
///                  ///
///   toml section   ///
///                  ///
////////////////////////

void toml_section_dispose(toml_section_t* section)
{
    if (section == NULL)
        return;

    for (size_t i = 0; i < section->sectionCount; i++)
        toml_section_dispose(&section->sections[i]);

    for (size_t i = 0; i < section->propertyCount; i++)
        toml_property_dispose(&section->properties[i]);

    safefree((void*)section->name);
    safefree((void*)section->properties);
    safefree((void*)section->sections);

    memset(section, 0, sizeof(toml_section_t));
}

const char* toml_section_get_full_name(toml_section_t* section)
{
    if (section == NULL)
        return NULL;

    if (section->parent == NULL)
        return strdup(section->name);

    char* parentSectionName = (char*)toml_section_get_full_name(section->parent);
    char* parent = strdup(parentSectionName);
    parent = (char*)realloc(parent, strlen(parent) + strlen(section->name) + 2);
    free(parentSectionName);
    parent = strcat(parent, ".");
    parent = strcat(parent, section->name);
    return parent;
}

void toml_section_save(toml_section_t* section, FILE* file, const char* prefix)
{
    if (section == NULL || file == NULL)
        return;

    if (section->name)
    {
        fprintf(file, "[");
        if (prefix != NULL)
            fprintf(file, "%s.", prefix);
        fprintf(file, "%s]\n", section->name);
    }

    if (section->propertyCount != 0)
    {
        for (size_t i = 0; i < section->propertyCount; i++)
            toml_property_save(&section->properties[i], file);
    }
    fprintf(file, "\n");

    if (section->sectionCount == 0)
    {
        fflush(file);
        return;
    }

    char* newSectionPrefix = strdup("");
    if (prefix != NULL)
    {
        newSectionPrefix = strdup(prefix);
        newSectionPrefix = (char*)realloc(newSectionPrefix, strlen(prefix)+2);
        newSectionPrefix = strcat(newSectionPrefix, ".");
    }
    newSectionPrefix = (char*)realloc(newSectionPrefix, strlen(newSectionPrefix) + strlen(section->name) + 1);
    newSectionPrefix = strcat(newSectionPrefix, section->name);
    for (size_t i = 0; i < section->sectionCount; i++)
        toml_section_save(&section->sections[i], file, newSectionPrefix);
    free(newSectionPrefix);

    fflush(file);
}

toml_property_t* toml_section_get(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return NULL;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        for (size_t i = 0; i < section->propertyCount; i++)
        {
            if (strcmp(section->properties[i].name, str) != 0)
                continue;

            free(str);
            return &section->properties[i];
        }
        free(str);
        return NULL;
    }

    sectionDivider[0] = 0;
    sectionDivider++;
    if (!toml_section_has_section(section, str))
    {
        free(str);
        return 0;
    }

    toml_section_t* subSection = toml_section_get_section(section, str);
    toml_property_t* result = toml_section_get(subSection, sectionDivider);
    free(str);
    return result;
}

toml_section_t* toml_section_get_section(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return NULL;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        for (size_t i = 0; i < section->sectionCount; i++)
        {
            if (strcmp(section->sections[i].name, str) != 0)
                continue;

            free(str);
            return &section->sections[i];
        }
        free(str);
        return NULL;
    }

    sectionDivider[0] = 0;
    sectionDivider++;
    if (!toml_section_has_section(section, str))
    {
        free(str);
        return NULL;
    }

    toml_section_t* subSection = toml_section_get_section(section, str);
    toml_section_t* result = toml_section_get_section(subSection, sectionDivider);
    free(str);
    return result;
}

int toml_section_has_property(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return 0;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        for (size_t i = 0; i < section->propertyCount; i++)
        {
            if (strcmp(section->properties[i].name, name) != 0)
                continue;

            free(str);
            return 1;
        }
        free(str);
        return 0;
    }

    sectionDivider[0] = 0;
    sectionDivider++;
    if (!toml_section_has_section(section, name))
    {
        free(str);
        return 0;
    }

    toml_section_t* subSection = toml_section_get_section(section, name);
    int result = toml_section_has_property(subSection, sectionDivider);
    free(str);
    return result;
}

int toml_section_has_section(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return 0;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        for (size_t i = 0; i < section->sectionCount; i++)
        {
            if (strcmp(section->sections[i].name, name) != 0)
                continue;

            free(str);
            return 1;
        }
        free(str);
        return 0;
    }

    sectionDivider[0] = 0;
    sectionDivider++;
    if (!toml_section_has_section(section, str))
    {
        free(str);
        return 0;
    }

    toml_section_t* subSection = toml_section_get_section(section, str);
    int result = toml_section_has_section(subSection, sectionDivider);
    free(str);
    return result;
}

toml_property_t* toml_section_add_property(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return NULL;

    if (toml_section_has_section(section, name))
        return NULL;

    if (toml_section_has_property(section, name))
        return toml_section_get(section, name);

    toml_property_t propertry = TOML_PROPERTY_EMPTY;
    toml_property_t* propertryPtr = NULL;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        propertry.name = strdup(name);
        propertry.parent = section;

        section->propertyCount++;
        section->properties = (toml_property_t*)realloc(section->properties, section->propertyCount*sizeof(toml_property_t));
        propertryPtr = &section->properties[section->propertyCount-1];
        memcpy(propertryPtr, &propertry, sizeof(toml_property_t));
    }
    else
    {
        sectionDivider[0] = 0;
        sectionDivider++;
        toml_section_t* nextSection = toml_section_add_section(section, str);
        if (nextSection == NULL)
        {
            free(str);
            return NULL;
        }

        propertryPtr = toml_section_add_property(nextSection, sectionDivider);
    }

    free(str);
    return propertryPtr;
}

toml_section_t* toml_section_add_section(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return NULL;

    if (toml_section_has_section(section, name))
        return toml_section_get_section(section, name);

    toml_section_t newSection = TOML_SECTION_EMPTY;
    toml_section_t* newSectionPtr = NULL;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        newSection.name = strdup(name);
        newSection.parent = section;

        section->sectionCount++;
        section->sections = (toml_section_t*)realloc(section->sections, section->sectionCount*sizeof(toml_section_t));
        newSectionPtr = &section->sections[section->sectionCount-1];
        memcpy(newSectionPtr, &newSection, sizeof(toml_section_t));
    }
    else
    {
        sectionDivider[0] = 0;
        sectionDivider++;

        toml_section_t* nextSection = toml_section_add_section(section, str);
        if (nextSection == NULL)
        {
            free(str);
            return NULL;
        }

        newSectionPtr = toml_section_add_section(nextSection, sectionDivider);
    }

    free(str);
    return newSectionPtr;
}

void toml_section_remove_property(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return;

    if (toml_section_has_section(section, name))
        return;

    if (!toml_section_has_property(section, name))
        return;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        size_t index = 0;
        for (; index < section->propertyCount; index++)
        {
            if (strcmp(name, section->properties[index].name) == 0)
                break;
        }
        toml_property_dispose(&section->properties[index]);
        if (index != section->propertyCount-1)
        {
            toml_property_t tmp = section->properties[section->propertyCount-1];
            section->properties[section->propertyCount-1] = section->properties[index];
            section->properties[index] = tmp;
        }

        section->propertyCount--;
        section->properties = (toml_property_t*)realloc(section->properties, section->propertyCount*sizeof(toml_property_t));
    }
    else
    {
        sectionDivider[0] = 0;
        sectionDivider++;
        toml_section_t* nextSection = toml_section_get_section(section, str);
        if (nextSection == NULL)
        {
            free(str);
            return;
        }

        toml_section_remove_property(nextSection, sectionDivider);
    }

    free(str);
}

void toml_section_remove_section(toml_section_t* section, const char* name)
{
    if (section == NULL || name == NULL || strlen(name) == 0)
        return;

    if (!toml_section_has_section(section, name))
        return;

    char* str = strdup(name);
    char* sectionDivider = (char*)strchr(str, '.');
    if (sectionDivider == NULL)
    {
        size_t index = 0;
        for (; index < section->sectionCount; index++)
        {
            if (strcmp(name, section->sections[index].name) == 0)
                break;
        }
        toml_section_dispose(&section->sections[index]);
        if (index != section->sectionCount-1)
        {
            toml_section_t tmp = section->sections[section->sectionCount-1];
            section->sections[section->sectionCount-1] = section->sections[index];
            section->sections[index] = tmp;
        }

        section->sectionCount--;
        section->sections = (toml_section_t*)realloc(section->sections, section->sectionCount*sizeof(toml_section_t));
    }
    else
    {
        sectionDivider[0] = 0;
        sectionDivider++;
        toml_section_t* nextSection = toml_section_get_section(section, str);
        if (nextSection == NULL)
        {
            free(str);
            return;
        }

        toml_section_remove_section(nextSection, sectionDivider);
    }

    free(str);
}

int toml_section_cmp(toml_section_t* a, toml_section_t* b)
{
    if (a == NULL || b == NULL)
        return -1;

    if (a->propertyCount != b->propertyCount)
        return a->propertyCount - b->propertyCount;

    if (a->sectionCount != b->sectionCount)
        return a->sectionCount - b->sectionCount;

    return strcmp(a->name, b->name);
}


////////////////////////////
///                      ///
///   toml file parser   ///
///                      ///
////////////////////////////

toml_section_t toml_file_open(FILE* file)
{
    if (file == NULL)
        return TOML_SECTION_EMPTY;

    toml_section_t toml = TOML_SECTION_EMPTY;

    toml_section_t* currentSection = &toml;
    char* split0 = NULL;
    char* split1 = NULL;

    char line[4096];
    size_t lineLength = 0;
    while (fgets(line, 4096, file) != NULL)
    {
        strtrim(line);
        lineLength = strlen(line);
        if (lineLength == 0)
            continue;

        if (strcmp(line, "[]") == 0)
        {
            currentSection = &toml;
            continue;
        }

        if (line[0] == '[' && line[lineLength-1] == ']')
        {
            memmove(line, &line[1], lineLength-2);
            line[lineLength-2] = 0;
            lineLength -= 2;
            currentSection = toml_section_add_section(&toml, line);
            continue;
        }

        split0 = line;
        split1 = strchr(line, '=');
        if (!split1)
            continue;

        split1[0] = 0;
        split1++;

        strtrim(split0);
        strtrim(split1);

        toml_property_t* property = NULL;
        property = toml_section_add_property(currentSection, split0);

        toml_property_set_value_from_string(property, split1);
    }
    return toml;
}
