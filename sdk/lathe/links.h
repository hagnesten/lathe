#pragma once

#include "basics.h"
#include "graphics.h"
#include "physics.h"
#include "devices.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct web {

		context* at = nullptr;
		int32_t ask ( const web_request& request ) const {

			int32_t number = 0;

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::ASK, &number, &request, nullptr ) ? number : 0;

		}

		int32_t get ( const char* address ) const {

			web_request made;

			made.address = address;

			return ask ( made );

		}

		web_answer look ( int32_t number ) const {

			web_answer out;

			if ( at->calls->web_ask )
				at->calls->web_ask ( at, web_act::LOOK, &number, nullptr, &out );

			return out;

		}

		bool say ( int32_t number, const char* words ) const {

			web_request made;

			made.body = words;
			made.size = words ? __builtin_strlen ( words ) : 0;
			made.words = true;

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::SAY, &number, &made, nullptr );

		}

		bool send ( int32_t number, const void* bytes, int64_t size ) const {

			web_request made;

			made.body = bytes;
			made.size = size;

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::SAY, &number, &made, nullptr );

		}

		bool hear ( int32_t number, web_answer& out ) const {

			return at->calls->web_ask && at->calls->web_ask ( at, web_act::HEAR, &number, nullptr, &out );

		}

		void end ( int32_t number ) const {

			if ( at->calls->web_ask )
				at->calls->web_ask ( at, web_act::END, &number, nullptr, nullptr );

		}

	};

	struct seats {

		context* at = nullptr;

		bool allowed ( int32_t slot, const char* right ) const {

			return ask ( seat_act::ALLOWED, slot, right );

		}

		void allow ( int32_t slot, const char* right, bool on = true ) const {

			ask ( on ? seat_act::ALLOW : seat_act::FORBID, slot, right );

		}

		void remove ( int32_t slot ) const {

			ask ( seat_act::REMOVE, slot, "" );

		}

		void voice ( int32_t slot, uint32_t talks, uint32_t hears ) const {

			seat_request made;

			made.act = seat_act::VOICE;
			made.slot = slot;
			made.talks = talks;
			made.hears = hears;

			if ( at->calls->seat_ask )
				at->calls->seat_ask ( at, &made );

		}

		bool ask ( seat_act act, int32_t slot, const char* right ) const {

			seat_request made;

			made.act = act;
			made.slot = slot;
			made.right = right;

			return !at->calls->seat_ask || at->calls->seat_ask ( at, &made );

		}

	};

	inline probe probe_flat ( const collider_2d& shape, vector2 from, float angle ) {

		probe made;

		made.flat = true;
		made.from = { from.x, from.y, 0.0f };
		made.turn = { 0.0f, 0.0f, sin ( angle * 0.5f ), cos ( angle * 0.5f ) };
		made.shape.shape = shape.shape;
		made.shape.size = { shape.size.x, shape.size.y, 1.0f };
		made.shape.radius = shape.radius;
		made.shape.height = shape.height;
		made.shape.center = { shape.center.x, shape.center.y, 0.0f };

		return made;

	}

}