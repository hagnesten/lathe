#pragma once

#include "stock/essentials/integers/integers.h"

#define PHONES 43
#define PHONES_FORMANTS 3

namespace sound {

	enum class phone : uint8_t {

		REST,
		EE,
		IH,
		EY,
		EH,
		AE,
		AA,
		AO,
		OH,
		UU,
		OO,
		UH,
		ER,
		AX,
		AY,
		OW,
		OY,
		P,
		B,
		T,
		D,
		K,
		G,
		CH,
		J,
		F,
		V,
		TH,
		DH,
		S,
		Z,
		SH,
		ZH,
		H,
		M,
		N,
		NG,
		L,
		R,
		W,
		Y,
		FLAP,
		BREAK

	};

	enum class phone_kind : uint8_t {

		SILENCE,
		VOWEL,
		GLIDE,
		NASAL,
		HISS,
		STOP

	};

	struct phone_shape {

		const char* name;
		phone_kind kind;
		float from [ PHONES_FORMANTS ];
		float to [ PHONES_FORMANTS ];
		float voice;
		float breath;
		float hiss;
		float hiss_at;
		float hiss_wide;
		float seconds;

	};

	extern const phone_shape phone_shapes [ PHONES ];

	const phone_shape& phone_of ( phone which );

	bool phone_find ( const char* letters, int32_t count, phone& out );

	bool phone_rings ( phone which );

}