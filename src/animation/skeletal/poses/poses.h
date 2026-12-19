#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"

namespace animation {

	stock::quaternion poses_turn ( stock::quaternion a, stock::quaternion b, float amount );

	void poses_blend ( pose& into, const pose& toward, float amount, const stock::list < float >* mask );

	void poses_add ( pose& into, const pose& additive, float amount, const stock::list < float >* mask );

	void poses_difference ( const pose& value, const pose& reference, pose& out );

	void poses_mask ( const skeleton& on, const stock::list < stock::text >& names, stock::list < float >& out );

	void poses_copy ( const pose& from, pose& into );

}