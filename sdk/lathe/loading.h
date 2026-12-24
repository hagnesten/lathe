#pragma once

#include "basics.h"
#include "placement.h"
#include "assets.h"
#include "registry.h"
#include "engine.h"
#include "math.h"
#include "keeping.h"

namespace lathe {

	struct family {

		context* at = nullptr;

		entity parent ( entity which ) const {

			family_facts facts;

			at->calls->family_look ( at, which, &facts );

			return facts.parent;

		}

		family_facts children ( entity which ) const {

			family_facts facts;

			at->calls->family_look ( at, which, &facts );

			return facts;

		}

		entity top ( entity which ) const {

			entity highest = which;

			for ( entity above = parent ( which ); above.valid ( ); above = parent ( above ) )
				highest = above;

			return highest;

		}

		placed where ( entity which ) const {

			placed found;

			at->calls->family_place ( at, which, &found );

			return found;

		}

	};

	struct assets {

		context* at = nullptr;

		asset find ( const char* path ) const {

			return asset { at->calls->asset_find ( at, path ) };

		}

		const char* path ( asset which ) const {

			return at->calls->asset_path ( at, which.key );

		}

		asset_state load ( asset which ) const {

			return static_cast < asset_state > ( at->calls->asset_ask ( at, which.key, asset_verb::LOAD ) );

		}

		file_data read ( asset which ) const {

			file_data made;

			made.bytes = at->calls->asset_read ( at, which.key, &made.size );

			return made;

		}

		void drop ( asset which ) const {

			at->calls->asset_ask ( at, which.key, asset_verb::DROP );

		}

		asset_state state ( asset which ) const {

			return static_cast < asset_state > ( at->calls->asset_ask ( at, which.key, asset_verb::STATE ) );

		}

		bool ready ( asset which ) const {

			return state ( which ) == asset_state::READY;

		}

		int32_t left ( ) const {

			return static_cast < int32_t > ( at->calls->asset_ask ( at, 0, asset_verb::LEFT ) );

		}

	};

	struct parts {

		context* at = nullptr;

		part_state fetch ( const char* name ) const {

			return static_cast < part_state > ( at->calls->part_ask ( at, name, part_verb::FETCH ) );

		}

		part_state state ( const char* name ) const {

			return static_cast < part_state > ( at->calls->part_ask ( at, name, part_verb::STATE ) );

		}

		bool ready ( const char* name ) const {

			return state ( name ) == part_state::READY;

		}

		void stop ( const char* name ) const {

			at->calls->part_ask ( at, name, part_verb::STOP );

		}

		int64_t size ( const char* name ) const {

			return at->calls->part_ask ( at, name, part_verb::SIZE );

		}

		int64_t got ( const char* name ) const {

			return at->calls->part_ask ( at, name, part_verb::GOT );

		}

		float share ( const char* name ) const {

			int64_t whole = size ( name );

			return whole > 0 ? static_cast < float > ( static_cast < double > ( got ( name ) ) / static_cast < double > ( whole ) ) : ready ( name ) ? 1.0f : 0.0f;

		}

	};

}