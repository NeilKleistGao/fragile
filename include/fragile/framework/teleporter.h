#ifndef __FRAGILE_TELEPORTER_H__
#define __FRAGILE_TELEPORTER_H__

#include "fragile/framework/actor.h"
#include "physics/aabb.h"

#include <cstdint>

namespace fragile::framework {

class FTeleporter : public FActor {
	GDCLASS(FTeleporter, FActor)

private:
	int32_t target_placeholder{ 0 };

	Vector2 push_distance{};

	physics::FAABB* area{ nullptr };

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	void set_target_placeholder(int32_t v) { target_placeholder = v; }
	[[nodiscard]] int32_t get_target_placeholder() const { return target_placeholder; }

	void set_push_distance(const Vector2& v) { push_distance = v; }
	[[nodiscard]] Vector2 get_push_distance() const { return push_distance; }

	void handle_player_entered(FActor* actor) const;
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_TELEPORTER_H__
