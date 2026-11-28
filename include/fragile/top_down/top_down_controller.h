#ifndef __FRAGILE_TOP_DOWN_CONTROLLER_H__
#define __FRAGILE_TOP_DOWN_CONTROLLER_H__

#include "../framework/player_controller.h"

#include <godot_cpp/classes/wrapped.hpp>

namespace fragile::top_down {

using FPlayerController = framework::FPlayerController;

class FTopDownController : public FPlayerController {
	GDCLASS(FTopDownController, FPlayerController)

private:
	StringName move_up_action;
	StringName move_down_action;
	StringName move_left_action;
	StringName move_right_action;

	void move_up(bool started, bool ongoing, bool completed, float strength) const;
	void move_down(bool started, bool ongoing, bool completed, float strength) const;
	void move_left(bool started, bool ongoing, bool completed, float strength) const;
	void move_right(bool started, bool ongoing, bool completed, float strength) const;

protected:
	static void _bind_methods();

public:
	void set_move_up_action(const StringName& action) { move_up_action = action; }
	[[nodiscard]] StringName get_move_up_action() const { return move_up_action; }
	void set_move_down_action(const StringName& action) { move_down_action = action; }
	[[nodiscard]] StringName get_move_down_action() const { return move_down_action; }
	void set_move_left_action(const StringName& action) { move_left_action = action; }
	[[nodiscard]] StringName get_move_left_action() const { return move_left_action; }
	void set_move_right_action(const StringName& action) { move_right_action = action; }
	[[nodiscard]] StringName get_move_right_action() const { return move_right_action; }

	void control(framework::FPawn* pawn) override;
	void remove_control() override;
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_CONTROLLER_H__
