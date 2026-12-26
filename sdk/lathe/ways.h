#pragma once

#include "basics.h"
#include "navigation.h"
#include "engine.h"

namespace lathe {

	struct ways {

		context* at = nullptr;

		bool nearest ( vector3 point, vector3& out, entity who = entity ( ) ) const {

			way_ask ask;
			way_found found;

			ask.kind = way_kind::NEAREST;
			ask.from = point;
			ask.who = who;
			many ( &ask, 1, &found );
			out = found.at;

			return found.found;

		}

		float length ( vector3 from, vector3 to, entity who = entity ( ) ) const {

			way_ask ask;
			way_found found;

			ask.from = from;
			ask.to = to;
			ask.who = who;
			many ( &ask, 1, &found );

			return found.found ? found.length : -1.0f;

		}

		int32_t find ( vector3 from, vector3 to, vector3* corners, int32_t most, entity who = entity ( ) ) const {

			way_ask ask;
			way_found found;

			ask.from = from;
			ask.to = to;
			ask.who = who;

			if ( !at->calls->ways_ask || !corners || most <= 0 )
				return 0;

			at->calls->ways_ask ( at, &ask, 1, &found, corners, most );

			return found.corners < most ? found.corners : most;

		}

		bool clear ( vector3 from, vector3 to, vector3& stopped, entity who = entity ( ) ) const {

			way_ask ask;
			way_found found;

			ask.kind = way_kind::STRAIGHT;
			ask.from = from;
			ask.to = to;
			ask.who = who;
			many ( &ask, 1, &found );
			stopped = found.at;

			return found.found;

		}

		void many ( const way_ask* list, int32_t count, way_found* out ) const {

			for ( int32_t i = 0; i < count; i++ )
				out [ i ] = way_found ( );

			if ( at->calls->ways_ask && count > 0 )
				at->calls->ways_ask ( at, list, count, out, nullptr, 0 );

		}

	};

}