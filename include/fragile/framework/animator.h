#ifndef __FRAGILE_ANIMATOR_H__
#define __FRAGILE_ANIMATOR_H__

#include "info.h"

namespace fragile::framework {

class FAnimator : public FInfo {
	GDCLASS(FAnimator, FInfo)
protected:
	static void _bind_methods();
};

}	 // namespace fragile::framework

#endif	// __FRAGILE_ANIMATOR_H__
