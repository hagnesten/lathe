#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/outfits/listing/listing.h"

#define OUTFIT_SHAPE_SAME 0.001f

namespace models {

	struct outfit_worn {

		stock::list < int32_t > choices;
		stock::list < float > shapes;
		stock::list < uint32_t > tints;

	};

	stock::text outfits_bare ( const stock::text& path );

	stock::text outfits_words ( const stock::text& path );

	bool outfits_is ( const stock::text& path );

	void outfits_usual ( const outfit& of, outfit_worn& out );

	bool outfits_wear ( const outfit& of, const stock::text& name, const stock::text& value, outfit_worn& into, stock::text& why );

	bool outfits_worn ( const outfit& of, const stock::text& words, outfit_worn& out, stock::text& why );

	stock::text outfits_path ( const stock::text& bare, const outfit& of, const outfit_worn& worn );

}