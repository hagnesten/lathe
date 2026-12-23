#pragma once

#include "stock/essentials/integers/integers.h"
#include "physics/collision/manifolds/manifolds.h"

namespace physics {

	struct contact {

		int32_t a = -1;
		int32_t b = -1;
		uint64_t key_a = 0;
		uint64_t key_b = 0;
		int64_t part = -1;
		stock::vector3 block;
		manifold found;
		float friction = 0.6f;
		float restitution = 0.0f;
		bool touching = false;
		bool sensor = false;
		bool driven = false;

	};

	void contacts_mix ( contact& one, const shape& a, const shape& b );

	void contacts_remember ( contact& one, const contact& before );

}