
#ifndef __FRAGILE_REGISTER_HELPER_H__
#define __FRAGILE_REGISTER_HELPER_H__

#include <godot_cpp/core/class_db.hpp>

#define CONCAT(__X__, __Y__) __X__##__Y__
#define STR(__X__) #__X__

#define ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, __VARIANT__, __OBJ_TYPE__)                                                                                     \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(set_##__NAME__), __PARAM__), &__CLASS__::CONCAT(set_, __NAME__));                                                         \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(get_##__NAME__)), &__CLASS__::CONCAT(get_, __NAME__));                                                                    \
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::__VARIANT__, STR(__NAME__), godot::PROPERTY_HINT_RESOURCE_TYPE, __OBJ_TYPE__), STR(set_##__NAME__), STR(get_##__NAME__))

#define ADD_FRAGILE_PROPERTIES(__CLASS__, __NAME__, __PARAM__, __OBJ_TYPE__)                                                                                       \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(set_##__NAME__), __PARAM__), &__CLASS__::CONCAT(set_, __NAME__));                                                \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(get_##__NAME__)), &__CLASS__::CONCAT(get_, __NAME__));                                                           \
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::ARRAY, STR(__NAME__), godot::PROPERTY_HINT_ARRAY_TYPE, __OBJ_TYPE__), STR(set_##__NAME__), STR(get_##__NAME__))

#define ADD_OBJECT_PROPERTY(__CLASS__, __NAME__, __PARAM__, __OBJ_TYPE__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, OBJECT, __OBJ_TYPE__)

#define ADD_PREFAB_PROPERTY(__CLASS__, __NAME__) ADD_OBJECT_PROPERTY(__CLASS__, __NAME__, "prefab", "PackedScene")

#define ADD_NAME_PROPERTY(__CLASS__, __NAME__, __PARAM__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, STRING_NAME, "StringName")

#define ADD_INT_PROPERTY(__CLASS__, __NAME__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, "v", INT, "int")

#define ADD_FLOAT_PROPERTY(__CLASS__, __NAME__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, "v", FLOAT, "float")

#define ADD_BOOL_PROPERTY(__CLASS__, __NAME__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, "flag", BOOL, "bool")

#define ADD_VEC2_PROPERTY(__CLASS__, __NAME__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, "v", VECTOR2, "Vector2")

#define ADD_SHAPE2D_PROPERTY(__CLASS__, __NAME__, __PARAM__) ADD_OBJECT_PROPERTY(__CLASS__, __NAME__, __PARAM__, "Shape2D")

#define ADD_COLOR_PROPERTY(__CLASS__, __NAME__, __PARAM__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, COLOR, "Color")

#define ADD_DICTIONARY_PROPERTY(__CLASS__, __NAME__, __PARAM__, __TYPE__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, DICTIONARY, __TYPE__)

#define ADD_NODE_PATH_PROPERTY(__CLASS__, __NAME__, __PARAM__) ADD_FRAGILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, NODE_PATH, "NodePath")

#define ADD_NODE_PATH_PROPERTIES(__CLASS__, __NAME__, __PARAM__) ADD_FRAGILE_PROPERTIES(__CLASS__, __NAME__, __PARAM__, "NodePath")

#define ADD_PHYSICS2D_PROPERTY(__CLASS__, __NAME__, __PARAM__)                                                                           \
	ADD_SETTER_GETTER(__CLASS__, __NAME__, __PARAM__);                                                                                     \
	ADD_PROPERTY(PropertyInfo(Variant::INT, STR(__NAME__), PROPERTY_HINT_LAYERS_2D_PHYSICS, ""), STR(set_##__NAME__), STR(get_##__NAME__))

#define ADD_NAVI2D_PROPERTY(__CLASS__, __NAME__, __PARAM__)                                                                                 \
	ADD_SETTER_GETTER(__CLASS__, __NAME__, __PARAM__);                                                                                        \
	ADD_PROPERTY(PropertyInfo(Variant::INT, STR(__NAME__), PROPERTY_HINT_LAYERS_2D_NAVIGATION, ""), STR(set_##__NAME__), STR(get_##__NAME__))

#define ADD_ENUM_PROPERTY(__CLASS__, __NAME__, __PARAM__, __ENUMS__)                                                               \
	ADD_SETTER_GETTER(__CLASS__, __NAME__, __PARAM__);                                                                               \
	ADD_PROPERTY(PropertyInfo(Variant::INT, STR(__NAME__), PROPERTY_HINT_ENUM, __ENUMS__), STR(set_##__NAME__), STR(get_##__NAME__))

#define ADD_FILE_PROPERTY(__CLASS__, __NAME__, __PARAM__, __FILTER__)                                                                                       \
	ADD_SETTER_GETTER(__CLASS__, __NAME__, __PARAM__);                                                                                                        \
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::STRING, STR(__NAME__), godot::PROPERTY_HINT_FILE, __FILTER__), STR(set_##__NAME__), STR(get_##__NAME__))

#define ADD_STORAGE_PROPERTY(__CLASS__, __NAME__, __PARAM__, __VARIANT__)                                                                                                               \
	ADD_SETTER_GETTER(__CLASS__, __NAME__, __PARAM__);                                                                                                                                    \
	ADD_PROPERTY(godot::PropertyInfo(godot::Variant::__VARIANT__, STR(__NAME__), godot::PROPERTY_HINT_NONE, "", godot::PROPERTY_USAGE_STORAGE), STR(set_##__NAME__), STR(get_##__NAME__))

// ##__VA_ARGS__ (a GNU extension honored by GCC, Clang and MSVC) drops the
// comma when no argument names are passed, so a zero-argument method such as
// ADD_METHOD(FPawn, get_controller) expands to D_METHOD("get_controller")
// instead of the ill-formed D_METHOD("get_controller", ) outside MSVC's
// traditional preprocessor.
#define ADD_METHOD(__CLASS__, __NAME__, ...)                                                       \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(__NAME__), ##__VA_ARGS__), &__CLASS__::__NAME__)

#define ADD_STATIC_METHOD(__CLASS__, __NAME__, ...)                                                                       \
	godot::ClassDB::bind_static_method(STR(__CLASS__), godot::D_METHOD(STR(__NAME__), ##__VA_ARGS__), &__CLASS__::__NAME__)

#define ADD_SETTER_GETTER(__CLASS__, __NAME__, ...)                                                                     \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(set_##__NAME__), ##__VA_ARGS__), &__CLASS__::CONCAT(set_, __NAME__)); \
	godot::ClassDB::bind_method(godot::D_METHOD(STR(get_##__NAME__)), &__CLASS__::CONCAT(get_, __NAME__))

#define FORWARD_PROPERTY_FROM(__INTERFACE__, __TYPE__, __NAME__)  \
	void set_##__NAME__(const __TYPE__& value) {                    \
		::fragile::interface::__INTERFACE__::set_##__NAME__(value);   \
	}                                                               \
	[[nodiscard]] __TYPE__ get_##__NAME__() const {                 \
		return ::fragile::interface::__INTERFACE__::get_##__NAME__(); \
	}

#endif	// __FRAGILE_REGISTER_HELPER_H__
