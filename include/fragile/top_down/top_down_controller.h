#ifndef __FRAGILE_TOP_DOWN_CONTROLLER_H__
#define __FRAGILE_TOP_DOWN_CONTROLLER_H__

#include "../framework/player_controller.h"
#include "fragile/framework/enhanced_input.h"

#include <godot_cpp/classes/wrapped.hpp>

namespace fragile::top_down {

using FEnhancedInput = framework::FEnhancedInput;
using FPlayerController = framework::FPlayerController;

/**
 * @brief Player controller that moves its pawn with four direction actions.
 *
 * Possession binds the configured InputMap actions (move_up_action,
 * move_down_action, move_left_action, move_right_action) to handlers on the
 * pawn's input component; while an action is held its strength is added to
 * the pawn's movement input through FPawn::add_movement_input(). A movement
 * component such as FTopDownMovementComponent then turns that input into
 * motion. Releasing possession unbinds the actions again.
 */
class FTopDownController : public FPlayerController {
	GDCLASS(FTopDownController, FPlayerController)

private:
	/** @brief Action that moves the pawn up while held. */
	StringName move_up_action;
	/** @brief Action that moves the pawn down while held. */
	StringName move_down_action;
	/** @brief Action that moves the pawn left while held. */
	StringName move_left_action;
	/** @brief Action that moves the pawn right while held. */
	StringName move_right_action;

	/**
	 * @brief Input handler that pushes the pawn up while its action is held.
	 *
	 * Bound to move_up_action on the pawn's input component while this
	 * controller possesses it. Sets the facing direction on INPUT_STARTED
	 * and adds upward movement input on INPUT_ONGOING, scaled by @p
	 * strength; INPUT_COMPLETED is ignored.
	 */
	void move_up(FEnhancedInput::InputEventType type, float strength) const;

	/**
	 * @brief Input handler that pushes the pawn down while its action is held.
	 *
	 * Same contract as move_up(): adds downward movement input on
	 * INPUT_ONGOING, scaled by @p strength.
	 */
	void move_down(FEnhancedInput::InputEventType type, float strength) const;

	/**
	 * @brief Input handler that pushes the pawn left while its action is held.
	 *
	 * Same contract as move_up(): adds leftward movement input on
	 * INPUT_ONGOING, scaled by @p strength.
	 */
	void move_left(FEnhancedInput::InputEventType type, float strength) const;

	/**
	 * @brief Input handler that pushes the pawn right while its action is held.
	 *
	 * Same contract as move_up(): adds rightward movement input on
	 * INPUT_ONGOING, scaled by @p strength.
	 */
	void move_right(FEnhancedInput::InputEventType type, float strength) const;

protected:
	static void _bind_methods();

public:
	/** @brief Sets the action that moves the pawn up. */
	void set_move_up_action(const StringName& action) { move_up_action = action; }
	/** @brief Returns the action that moves the pawn up. */
	[[nodiscard]] StringName get_move_up_action() const { return move_up_action; }
	/** @brief Sets the action that moves the pawn down. */
	void set_move_down_action(const StringName& action) { move_down_action = action; }
	/** @brief Returns the action that moves the pawn down. */
	[[nodiscard]] StringName get_move_down_action() const { return move_down_action; }
	/** @brief Sets the action that moves the pawn left. */
	void set_move_left_action(const StringName& action) { move_left_action = action; }
	/** @brief Returns the action that moves the pawn left. */
	[[nodiscard]] StringName get_move_left_action() const { return move_left_action; }
	/** @brief Sets the action that moves the pawn right. */
	void set_move_right_action(const StringName& action) { move_right_action = action; }
	/** @brief Returns the action that moves the pawn right. */
	[[nodiscard]] StringName get_move_right_action() const { return move_right_action; }

	/**
	 * @brief Possesses @p pawn and binds the four movement actions.
	 *
	 * Delegates the relation to FPlayerController::control() and then binds
	 * the move_up/down/left/right_action handlers on the pawn's input
	 * component.
	 *
	 * @param pawn Pawn to possess; @c nullptr is refused by FController.
	 */
	void control(framework::FPawn* pawn) override;

	/**
	 * @brief Unbinds the four movement actions and releases the pawn.
	 *
	 * Removes the handlers bound by control() before delegating to
	 * FPlayerController::remove_control().
	 */
	void remove_control() override;
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_CONTROLLER_H__
