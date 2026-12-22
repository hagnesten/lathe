#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/tones/tone/tone.h"

#define MENDING_ACROSS 208.0f
#define MENDING_DOWN 24.0f
#define MENDING_HEAD 24.0f
#define MENDING_ROW 20.0f

namespace sound {

	bool mending_leads ( const tone& in, const char* from, const char* to );

	void mending_order ( tone& in );

	void mending_rename ( tone& in, const stock::text& was, const stock::text& name );

	bool mending_remove ( tone& in, const stock::text& name, stock::text& why );

	void mending_place ( tone& in );

	float mending_height ( tone_kind kind );

}