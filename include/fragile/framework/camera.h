#ifndef __FRAGILE_CAMERA_H__
#define __FRAGILE_CAMERA_H__

#include "fragile/global.h"

#include <godot_cpp/classes/camera2d.hpp>

namespace fragile::framework {

class FCamera : public Camera2D {
	GDCLASS(FCamera, Camera2D)

protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_CAMERA_H__
