#ifndef __FRAGILE_AI_CONTROLLER_H__
#define __FRAGILE_AI_CONTROLLER_H__

#include "controller.h"

#include <cstdint>
#include <godot_cpp/classes/navigation_agent2d.hpp>
#include <godot_cpp/classes/wrapped.hpp>
#include <variant>

namespace fragile::framework {

class FAIController : public FController {
	GDCLASS(FAIController, FController);

private:
	NavigationAgent2D* navi_agent{ nullptr };

	struct ActorTarget {
		uint64_t actor_id;
	};

	struct PointTarget {
		Vector2 position;
	};

	struct NoTarget {};

	using Target = std::variant<ActorTarget, PointTarget, NoTarget>;

	Target move_target{ NoTarget{} };

	void try_to_move();
	void try_to_move(const Vector2& target) const;

	bool is_stopped{ false };

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	void move_to_actor(FActor* target);
	void move_to_point(const Vector2& point);
	void clear_move_target();

	void stop_brain() { is_stopped = true; }
	void resume_brain() { is_stopped = false; }

	// TODO: focus
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_AI_CONTROLLER_H__
