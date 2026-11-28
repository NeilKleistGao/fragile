#ifndef __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
#define __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__

#include "../framework/info.h"

namespace fragile::top_down {

using FInfo = framework::FInfo;

class FTopDownMovementComponent : public FInfo {
	GDCLASS(FTopDownMovementComponent, FInfo)

private:
	float max_speed{ 100.0f };

protected:
	static void _bind_methods();

public:
	void set_max_speed(float v) { max_speed = v; }
	[[nodiscard]] float get_max_speed() const { return max_speed; }

	void _physics_process(double p_delta) override;
};

}	 // namespace fragile::top_down

#endif	// __FRAGILE_TOP_DOWN_MOVEMENT_COMPONENT_H__
