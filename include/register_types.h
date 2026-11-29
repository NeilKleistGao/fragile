#pragma once

#include <godot_cpp/godot.hpp>

using namespace godot;

/**
 * @brief Registers the fragile classes and the "EnhancedInput" singleton.
 *
 * The initializer bound by fragile_library_init(); runs at
 * MODULE_INITIALIZATION_LEVEL_SCENE and does nothing at other levels.
 *
 * @param p_level Initialization level this call is made for.
 */
void initialize_fragile_module(ModuleInitializationLevel p_level);

/**
 * @brief Unregisters and frees the "EnhancedInput" singleton.
 *
 * The terminator bound by fragile_library_init(); runs at
 * MODULE_INITIALIZATION_LEVEL_SCENE and does nothing at other levels.
 *
 * @param p_level Initialization level this call is made for.
 */
void uninitialize_fragile_module(ModuleInitializationLevel p_level);
