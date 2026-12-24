#pragma once

#include "basics.h"
#include "registry.h"
#include "engine.h"
#include "math.h"
#include "rays.h"

namespace lathe {

	struct random {

		context* at = nullptr;

		random_stream start ( entity one = entity ( ) ) const {

			random_stream made;

			if ( at->calls->random_start )
				at->calls->random_start ( at, &one, &made );

			return made;

		}

	};

}