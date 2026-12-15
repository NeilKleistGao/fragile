#ifndef __FRAGILE_HIT_RESULT_H__
#define __FRAGILE_HIT_RESULT_H__

#include "../../global.h"
#include "godot_cpp/classes/ref_counted.hpp"

namespace fragile::framework {
class FActor;

namespace physics {

/**
 * @brief Outcome of a segment-collision query: the actor that was hit.
 *
 * Produced and returned by FCollider::hit_segment() and collected by
 * FPhysicsWorld::hit_all(); the caller inspects it through get_hit_actor().
 * A non-null Ref means the query hit
 * something, an empty Ref means it did not. The hit actor, contact point and
 * outward surface normal are recorded.
 */
class FHitResult : public RefCounted {
	GDCLASS(FHitResult, RefCounted);

private:
	/** @brief Actor reported as hit; @c nullptr when none was hit. */
	FActor* hit_actor{ nullptr };

	/**
	 * @brief Contact position recorded in the hit; (0, 0) until it is set.
	 */
	Vector2 hit_point{};

	/** @brief Outward unit surface normal at the contact. */
	Vector2 hit_normal{};

protected:
	static void _bind_methods();

public:
	/** @brief Sets the actor reported as hit. */
	void set_hit_actor(FActor* actor) { hit_actor = actor; }

	/** @brief Returns the actor reported as hit; @c nullptr when none was hit. */
	[[nodiscard]] FActor* get_hit_actor() const { return hit_actor; }

	/** @brief Sets the contact position recorded in the hit. */
	void set_hit_point(const Vector2& pos) { hit_point = pos; }
	/** @brief Returns the contact position recorded in the hit. */
	[[nodiscard]] Vector2 get_hit_point() const { return hit_point; }

	/** @brief Sets the outward unit surface normal at the contact. */
	void set_hit_normal(const Vector2& normal) { hit_normal = normal; }
	/** @brief Returns the outward unit surface normal at the contact. */
	[[nodiscard]] Vector2 get_hit_normal() const { return hit_normal; }
};

}	 // namespace physics
}	 // namespace fragile::framework
#endif	// __FRAGILE_HIT_RESULT_H__
