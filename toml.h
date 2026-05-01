/**
 * @file toml.h
 * @author GAMINGNOOBdev (https://github.com/GAMINGNOOBdev)
 * @brief A simple toml-like toml file parser/writer utility
 *
 * @note Define TOML_IMPLEMENTATION in ONE!! file where you include this header
 *
 * @copyright Copyright (c) GAMINGNOOBdev
 */
#ifndef __TOML_H_
#define __TOML_H_

#include <stdint.h>
#include <stdio.h>

///////////////////
///             ///
///   Defines   ///
///             ///
///////////////////

#define TOML_PROPERTY_INIT(_name, _type, _value, _arrayLength, _parent) (toml_property){.name=_name, .type=_type, .value=_value, .arrayLength=_arrayLength, .parent=_parent}
#define TOML_PROPERTY_EMPTY TOML_PROPERTY_INIT(0, 0, {0}, 0, 0)
#define TOML_SECTION_EMPTY (toml_section){.name=(const char*)0, .parent=(toml_section*)0, .sections=(toml_section*)0, .sectionCount=0, .properties=(toml_property*)0, .propertyCount=0}

#define FOREACH_PROPERTY(name, containerptr, handle) for (size_t i##name = 0; i##name < containerptr->propertyCount; i##name++) { toml_property* name = &containerptr->properties[i##name]; handle }
#define FOREACH_SECTION(name, containerptr, handle) for (size_t i##name = 0; i##name < containerptr->sectionCount; i##name++) { toml_section* name = &containerptr->sections[i##name]; handle }

#define TOML_PROPERTY_VALUE_TYPE_UNKNOWN  ((int)0)
#define TOML_PROPERTY_VALUE_TYPE_STRING   ((int)1)
#define TOML_PROPERTY_VALUE_TYPE_FLOAT    ((int)2)
#define TOML_PROPERTY_VALUE_TYPE_BOOL     ((int)3)
#define TOML_PROPERTY_VALUE_TYPE_INT      ((int)4)
#define TOML_PROPERTY_VALUE_TYPE_ARRAY    ((int)5)

struct toml_section;

//////////////////////////
///                    ///
///   util functions   ///
///                    ///
//////////////////////////

/**
 * @brief Estimate/guess value type from string
 *
 * @param value Value string
 * @returns Value type
 */
int toml_estimate_value_type(const char* value);

/**
 * @brief toml property type as string
 *
 * @param type Type
 * @returns Type name as string
 */
const char* toml_property_value_type_as_string(int type);

/////////////////////////
///                   ///
///   toml property   ///
///                   ///
/////////////////////////

typedef struct toml_property
{
    const char* name;
    int type;
    union {
        struct toml_property* arrayValue;
        const char* stringValue;
        float floatValue;
        int intValue;
        uint8_t boolValue;
    } value;
    int arrayLength;
    char quoteCharacter;

    struct toml_section* parent;
} toml_property;

/**
 * @brief Dispose a toml property
 *
 * @param property toml property
 */
void toml_property_dispose(toml_property* property);

/**
 * @brief Duplicates all contents of a property
 *
 * @note Returned property has to be disposed with `toml_property_dispose()`
 *
 * @param property toml property
 * @returns The property with all duplicated contents
 */
toml_property toml_property_duplicate(toml_property* property);

/**
 * @brief Get full toml property name
 *
 * @note Returned string has to be manually cleaned up by the used using `free()`
 *
 * @param property toml property
 * @returns Property name
 */
const char* toml_property_get_full_name(toml_property* property);

/**
 * @brief Add an array element to this property (if it is of the array type)
 *
 * @param property toml property
 * @param other Other property
 */
void toml_property_array_add(toml_property* property, toml_property* other);

/**
 * @brief Insert an array element to this property at the given index (pushes values at the index towards the end) (if it is of the array type)
 *
 * @param property toml property
 * @param index Index
 * @param other Other property
 */
void toml_property_array_insert_at(toml_property* property, int index, toml_property* other);

/**
 * @brief Remove an array element from this property (if it is of the array type)
 *
 * @param property toml property
 * @param index Index
 */
void toml_property_array_remove(toml_property* property, int index);

/**
 * @brief Set toml property value from a string
 *
 * @note `value` should be modifyable and will stay modified after use
 *
 * @param property toml property
 * @param value Value string
 */
void toml_property_set_value_from_string(toml_property* property, const char* value);

/**
 * @brief Set toml property value
 *
 * @note `value` should be modifyable and will stay modified after use
 *
 * @param property toml property
 * @param value Value
 */
void toml_property_set_string(toml_property* property, const char* value);

/**
 * @brief Set toml property value
 *
 * @param property toml property
 * @param value Value
 */
void toml_property_set_float(toml_property* property, float value);

/**
 * @brief Set toml property value
 *
 * @param property toml property
 * @param value Value
 */
void toml_property_set_bool(toml_property* property, uint8_t value);

/**
 * @brief Set toml property value
 *
 * @param property toml property
 * @param value Value
 */
void toml_property_set_int(toml_property* property, int value);

/**
 * @brief Set toml property value
 *
 * @param property toml property
 * @param len Array length
 * @param array Array of values
 */
void toml_property_set_array(toml_property* property, int len, toml_property array[]);

/**
 * @brief Save property to a file
 *
 * @param property toml property
 * @param file Output file
 */
void toml_property_save(toml_property* property, FILE* file);

/**
 * @brief Compare two properties to each other
 *
 * @param a First property
 * @param b Second property
 * @returns Comparison result, 0 if equal
 */
int toml_property_cmp(toml_property* a, toml_property* b);

////////////////////////
///                  ///
///   toml section   ///
///                  ///
////////////////////////

typedef struct toml_section
{
    const char* name;
    struct toml_section* parent;

    struct toml_section* sections;
    size_t sectionCount;

    struct toml_property* properties;
    size_t propertyCount;
} toml_section;

/**
 * @brief Dispose a toml section
 *
 * @param section toml section
 */
void toml_section_dispose(toml_section* section);

/**
 * @brief Get full toml section name
 *
 * @note Returned string has to be manually cleaned up by the used using `free()`
 *
 * @param section toml section
 * @returns Section name
 */
const char* toml_section_get_full_name(toml_section* section);

/**
 * @brief Save toml section to a file
 *
 * @param section toml section
 * @param file Output file
 * @param prefix Section name prefix
 */
void toml_section_save(toml_section* section, FILE* file, const char* prefix);

/**
 * @brief Get a property inside this section
 *
 * @param section toml section
 * @param name Property name
 * @returns The desired toml property
 */
toml_property* toml_section_get(toml_section* section, const char* name);

/**
 * @brief Get a section inside this section
 *
 * @param section toml section
 * @param name Section name
 * @returns The desired toml section
 */
toml_section* toml_section_get_section(toml_section* section, const char* name);

/**
 * @brief Get whether a property exists in this section
 *
 * @param section toml section
 * @param name Property name
 * @returns 0 if no, 1 if yes
 */
int toml_section_has_property(toml_section* section, const char* name);

/**
 * @brief Get whether a section exists in this section
 *
 * @param section toml section
 * @param name Section name
 * @returns 0 if no, 1 if yes
 */
int toml_section_has_section(toml_section* section, const char* name);

/**
 * @brief Add a property to this section
 *
 * @param section toml section
 * @param name Property name
 * @returns The newly created property
 */
toml_property* toml_section_add_property(toml_section* section, const char* name);

/**
 * @brief Add a section to this section
 *
 * @param section toml section
 * @param name Section name
 * @returns The newly created section
 */
toml_section* toml_section_add_section(toml_section* section, const char* name);

/**
 * @brief Remove a property from this section
 *
 * @param section toml section
 * @param name Property name
 */
void toml_section_remove_property(toml_section* section, const char* name);

/**
 * @brief Remove a section from this section
 *
 * @param section toml section
 * @param name Section name
 */
void toml_section_remove_section(toml_section* section, const char* name);

/**
 * @brief Compare two sections to each other
 *
 * @param a First section
 * @param b Second section
 * @returns Comparison result, 0 if equal
 */
int toml_section_cmp(toml_section* a, toml_section* b);

/////////////////////
///               ///
///   toml file   ///
///               ///
/////////////////////

/**
 * @brief Open and parse a toml file
 *
 * @param file Input file
 * @returns parsed toml file
 */
toml_section toml_file_open(FILE* file);

#endif
