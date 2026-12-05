#ifndef __FRAGILE_HIT_RESULT_H__
#define __FRAGILE_HIT_RESULT_H__

#include "../../global.h"
#include "godot_cpp/classes/ref_counted.hpp"

namespace fragile::framework {
class FActor;

namespace physics {
class FHitResult : public RefCounted {
	GDCLASS(FHitResult, RefCounted);

private:
	FActor* hit_actor{ nullptr };

	// TODO: other properties

protected:
	static void _bind_methods();

public:
	void set_hit_actor(FActor* actor) { hit_actor = actor; }
	[[nodiscard]] FActor* get_hit_actor() const { return hit_actor; }
};

}	 // namespace physics
}	 // namespace fragile::framework
#endif	// __FRAGILE_HIT_RESULT_H__
