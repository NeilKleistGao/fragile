#ifndef __FRAGILE_SINGLETON_H__
#define __FRAGILE_SINGLETON_H__

#include "../global.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/window.hpp>

namespace fragile::interface {

template <typename T>
class ISingleton {
protected:
	void predelete(const StringName& name) {
		// The scene tree owns this node at runtime and frees it before the module
		// terminator runs. Remove the engine singleton entry now: leaving a raw
		// pointer there would make get_singleton() hand out a dangling object for
		// the rest of the teardown.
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
