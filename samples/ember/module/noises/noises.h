#pragma once

#include "parts/parts.h"

namespace ember {

	[[lathe::system ( after_tick )]]
	void noises_ring ( lathe::events < happened > heard, lathe::sounds noise );

}