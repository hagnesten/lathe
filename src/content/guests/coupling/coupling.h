#pragma once
#include "stock/essentials/integers/integers.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define COUPLING_BODY 54
#define COUPLING_FLAT_BODY 50
#define COUPLING_ENDLESS 1.0e30

namespace content {

	enum class guest_joint : uint8_t {

		NONE,
		HINGE,
		FIXED,
		SPRING,
		CHARACTER,
		FREE,
		FLAT_HINGE,
		FLAT_FIXED,
		FLAT_SPRING,
		FLAT_DISTANCE,
		FLAT_SLIDER,
		FLAT_WHEEL,
		FLAT_FRICTION,
		FLAT_RELATIVE,
		FLAT_TARGET

	};

	guest_joint coupling_kind ( const guest_part& part );

	void coupling_put ( guest_turn& turn, const guest_stand& stand, uint64_t key );

	bool coupling_to ( guest_turn& turn, const guest_part& part, bool flat, uint64_t& to );

	bool coupling_joined ( const guest_turn& turn, const guest_part& part );

	double coupling_strength ( const guest_part& part, const char* field );

	void coupling_vector ( guest_turn& turn, const guest_part& part, const char* from, uint64_t key, const char* to, bool axis );

	void coupling_deep ( guest_turn& turn, const guest_part& part, guest_joint kind, uint64_t key );

	void coupling_axes ( guest_turn& turn, const guest_part& part, uint64_t key );

	void coupling_flat ( guest_turn& turn, const guest_part& part, guest_joint kind, uint64_t key );

	void coupling_range ( guest_turn& turn, uint64_t key, const char* kind, double least, double most, bool turned );

	void coupling_flat_vector ( guest_turn& turn, const guest_part& part, const char* from, uint64_t key, const char* to, bool local );

	double coupling_mass ( const guest_turn& turn, const guest_part& part );

}