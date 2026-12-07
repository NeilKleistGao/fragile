#ifndef __FRAGILE_SINGLETON_H__
#define __FRAGILE_SINGLETON_H__

#include "../global.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/window.hpp>

namespace fragile::interface {

/**
 * @brief CRTP helper for classes registered as engine singletons.
 *
 * Mixed in through IMPLEMENTS(ISingleton<T>) by the singleton classes
 * (FEnhancedInput, FTerrainProfile). @p T is the deriving class; it is only
 * used for the identity cast in predelete(). The registration itself
 * happens in register_types.cpp, which also schedules the singleton's
 * attach_to_tree().
 */
template <typename T>
class ISingleton {
protected:
	/**
	 * @brief Unregisters the engine singleton @p name when it still points at this object.
	 *
	 * The scene tree owns this node at runtime and frees it before the module
	 * terminator runs. Remove the engine singleton entry now: leaving a raw
	 * pointer there would make get_singleton() hand out a dangling object for
	 * the rest of the teardown. A registration that has already been replaced
	 * or removed is left untouched. Call it from the deriving class's
	 * _notification() on NOTIFICATION_PREDELETE.
	 *
	 * @param name Name the singleton is registered under.
	 */
	void predelete(const StringName& name) {
		auto* engine = Engine::get_singleton();
		if (engine == nullptr || !engine->has_singleton(name)) {
			return;
		}
		if (Object::cast_to<T>(engine->get_singleton(name)) == this) {
			engine->unregister_singleton(name);
		}
	}
};

}	 // namespace fragile::interface

#endif	// __FRAGILE_SINGLETON_H__
