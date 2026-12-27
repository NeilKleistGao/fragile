#ifndef __FRAGILE_PAWN_H__
#define __FRAGILE_PAWN_H__

#include "fragile/framework/actor.h"
#include "fragile/framework/input_component.h"

#include <godot_cpp/core/gdvirtual.gen.inc>

namespace fragile::framework {

class FController;
class FAIController;

/**
 * @brief Base class for actors that can be possessed by a controller.
 *
 * Mirrors Unreal Engine's APawn: the physical representation of a player or
 * an AI-controlled entity inside the game world. Like any FActor a pawn
 * lives in an FLevel and can be spawned there by class name; unlike a plain
 * actor it is meant to be driven by an FController that takes possession of
 * it.
 *
 * Never free a pawn from user code: its lifetime belongs to the
 * framework. The FLevel that holds the pawn frees it along with the rest
 * of its actors.
 *
 * Its only state is the possessing FController, reported by
 * get_controller(). Derived classes add the actual representation of
 * the entity.
 */
class FPawn : public FActor {
	GDCLASS(FPawn, FActor)

private:
	/**
	 * @brief Direction the pawn faces; (1, 0) (right) until changed.
	 *
	 * A unit vector kept for presentation only: FTopDownController points it
	 * at the pressed direction when a movement action starts (downward when
	 * it first takes possession), and user code reads it through
	 * get_direction() to flip sprites or steer blend spaces. It never drives
	 * movement by itself.
	 */
	Vector2 direction{ 1, 0 };
	/**
	 * @brief Controller that currently possesses this pawn; @c nullptr when unpossessed.
	 *
	 * Set by FController::control() and cleared by
	 * FController::remove_control(). Never freed by the pawn.
	 */
	FController* controller{ nullptr };

	/**
	 * @brief Movement input accumulated since the last consume_movement().
	 *
	 * Filled by add_movement_input(); movement components drain it once per
	 * physics frame through consume_movement().
	 */
	Vector2 movement{};

	bool is_ai_controlled{ false };

protected:
	static void _bind_methods();

	/**
	 * @brief Hook for binding actions on a freshly attached input component.
	 *
	 * Declared as the overridable _setup_input_component() virtual: derived
	 * pawns (or scripts) override it to bind their actions on the component
	 * that on_input_component_setup() passes in.
	 */
	GDVIRTUAL1(_setup_input_component, FInputComponent*);

public:
	// Clears the controller's back-reference when this pawn is torn down.
	void _notification(int p_what);

	/**
	 * @brief Returns the controller that possesses this pawn.
	 *
	 * @return The controlling FController set by FController::control, or
	 *         @c nullptr when this pawn is unpossessed.
	 */
	[[nodiscard]] FController* get_controller() const;

	[[nodiscard]] FAIController* get_ai_controller() const;

	// FController::control() writes controller directly; the friendship keeps
	// the accessor read-only for every other caller.
	friend class FController;

	/**
	 * @brief Hands @p ic to this pawn's _setup_input_component() virtual.
	 *
	 * Called by FPlayerController right after it parents a fresh input
	 * component under this pawn, so the pawn can bind its actions on it.
	 *
	 * @param ic The newly attached input component.
	 */
	void on_input_component_setup(FInputComponent* ic);

	/**
	 * @brief Accumulates one movement input contribution.
	 *
	 * The contribution is @p direction normalized and scaled by @p scale;
	 * several calls stack up until a movement component drains them with
	 * consume_movement().
	 *
	 * @param direction Direction of the contribution; a zero vector adds nothing.
	 * @param scale Strength of the contribution, typically the action strength.
	 */
	void add_movement_input(const Vector2& direction, float scale);

	/**
	 * @brief Returns the accumulated movement input and resets it.
	 *
	 * @return The movement summed since the last call; the next call starts
	 *         from zero again.
	 */
	[[nodiscard]] Vector2 consume_movement();

	/**
	 * @brief Sets the direction this pawn faces unless its controller has locked direction updates.
	 *
	 * Ignored while the possessing FController reports is_direction_locked() == true.
	 *
	 * @param d Facing direction; movement controllers pass unit vectors.
	 */
	void set_direction(Vector2 d);

	/** @brief Returns the direction this pawn faces. */
	[[nodiscard]] Vector2 get_direction() const { return direction; }

	void set_is_ai_controlled(bool flag) { is_ai_controlled = flag; }
	[[nodiscard]] bool get_is_ai_controlled() const { return is_ai_controlled; }
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_PAWN_H__
