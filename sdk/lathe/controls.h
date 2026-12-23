#pragma once

#include "basics.h"
#include "input.h"
#include "graphics.h"
#include "physics.h"
#include "registry.h"
#include "engine.h"
#include "math.h"
#include "world.h"

namespace lathe {

	inline uint32_t input_way ( const vector2& move, bool mirrored ) {

		int32_t across = move.x > 0.5f ? 1 : move.x < -0.5f ? -1 : 0;
		int32_t along = move.y > 0.5f ? 1 : move.y < -0.5f ? -1 : 0;

		return static_cast < uint32_t > ( 5 + ( mirrored ? -across : across ) + along * 3 );

	}

	inline bool input_toward ( uint32_t way, uint32_t digit, bool held ) {

		if ( !held || digit % 2 == 1 )
			return way == digit;

		return digit == 4 || digit == 6 ? way % 3 == digit % 3 : ( way - 1 ) / 3 == ( digit - 1 ) / 3;

	}

	template < typename given_input >
	void input_past::note ( const given_input& given, double step, bool mirrored ) {

		uint32_t way = input_way ( given.start_move, mirrored );

		for ( uint32_t i = 0; i < count; i++ )
			marks [ i ].ago += static_cast < float > ( step );

		if ( count == 0 || marks [ 0 ].way != way )
			add ( static_cast < float > ( step ), 0, way );

		for ( uint32_t e = 0; e < given.event_count && e < LATHE_INPUT_EVENTS; e++ ) {

			const input_event& one = given.events [ e ];
			uint32_t press = one.down != 0 && one.action < LATHE_INPUT_NO_ACTION ? 1u << one.action : 0u;

			way = input_way ( one.move, mirrored );

			if ( press != 0 || marks [ 0 ].way != way )
				add ( static_cast < float > ( step * ( 1.0 - one.fraction ) ), press, way );

		}

		way = input_way ( given.move, mirrored );

		if ( marks [ 0 ].way != way )
			add ( 0.0f, 0, way );

	}

	inline bool input_past::pressed ( uint32_t action, float within ) {

		return entered ( "", action, within );

	}

	inline bool input_past::entered ( const char* motion, uint32_t action, float within, float pace, float charge ) {

		uint32_t bit = action < LATHE_INPUT_NO_ACTION ? 1u << action : 0u;

		if ( bit == 0 && count > 0 && led ( motion, 0, 0.0f, pace, charge ) ) {

			count = 1;

			return true;

		}

		for ( uint32_t i = 0; i < count && marks [ i ].ago <= within; i++ ) {

			if ( ( marks [ i ].pressed & bit ) == 0 || !led ( motion, i, marks [ i ].ago, pace, charge ) )
				continue;

			marks [ i ].pressed &= ~bit;

			return true;

		}

		return false;

	}

	inline void input_past::add ( float ago, uint32_t pressed, uint32_t way ) {

		if ( count == LATHE_INPUT_MARKS && marks [ count - 1 ].way == marks [ count - 2 ].way )
			marks [ count - 2 ].ago = marks [ count - 1 ].ago;

		count = count < LATHE_INPUT_MARKS ? count + 1 : LATHE_INPUT_MARKS;

		for ( uint32_t i = count - 1; i > 0; i-- )
			marks [ i ] = marks [ i - 1 ];

		marks [ 0 ] = { ago, pressed, way };

	}

	inline bool input_past::led ( const char* motion, uint32_t mark, float until, float pace, float charge ) const {

		float next = until;
		int32_t at = 0;

		while ( motion [ at ] != 0 )
			at++;

		while ( at > 0 ) {

			bool held = motion [ --at ] == ']' && at >= 2 && motion [ at - 2 ] == '[';
			uint32_t digit = static_cast < uint32_t > ( motion [ held ? at - 1 : at ] - '0' );

			at -= held ? 2 : 0;

			if ( digit < 1 || digit > 9 )
				return false;

			while ( mark < count && !input_toward ( marks [ mark ].way, digit, held ) )
				until = marks [ mark++ ].ago;

			if ( mark == count )
				return false;

			while ( mark + 1 < count && input_toward ( marks [ mark + 1 ].way, digit, held ) )
				mark++;

			float began = marks [ mark++ ].ago;

			if ( until - next > pace || ( held ? began - until < charge : at > 0 && began - until > pace ) )
				return false;

			next = began;
			until = began;

		}

		return true;

	}

	struct stretch {

		float from = 0.0f;
		float to = 0.0f;
		float seconds = 0.0f;
		vector2 move;
		vector2 aim;
		vector2 aim_to;
		uint32_t buttons = 0;
		uint32_t pressed = 0;
		uint32_t released = 0;

		vector2 aim_at ( float part ) const {

			return { aim.x + turn_between ( aim.x, aim_to.x ) * part, aim.y + ( aim_to.y - aim.y ) * part };

		}

	};

	struct stretch_walk {

		const input_event* events = nullptr;
		uint32_t count = 0;
		uint32_t at = 0;
		double step = 0.0;
		int32_t piece = 0;
		int32_t pieces = 1;
		vector2 aim_end;
		stretch whole;

		void enter ( ) {

			bool last = at >= count;

			whole.to = last ? 1.0f : events [ at ].fraction;
			whole.aim_to = last ? aim_end : events [ at ].aim;

			double seconds = static_cast < double > ( whole.to - whole.from ) * step;
			bool turning = whole.aim.x != whole.aim_to.x || whole.aim.y != whole.aim_to.y;

			whole.seconds = static_cast < float > ( seconds );
			piece = 0;
			pieces = turning ? static_cast < int32_t > ( seconds / LATHE_STRETCH_TURNING ) + 1 : 1;

		}

		stretch operator * ( ) const {

			if ( pieces == 1 )
				return whole;

			stretch part = whole;
			float share = 1.0f / static_cast < float > ( pieces );
			float begin = share * static_cast < float > ( piece );
			float end = piece + 1 == pieces ? 1.0f : share * static_cast < float > ( piece + 1 );

			part.from = whole.from + ( whole.to - whole.from ) * begin;
			part.to = whole.from + ( whole.to - whole.from ) * end;
			part.seconds = whole.seconds * share;
			part.aim = whole.aim_at ( begin );
			part.aim_to = whole.aim_at ( end );

			if ( piece > 0 ) {

				part.pressed = 0;
				part.released = 0;

			}

			return part;

		}

		stretch_walk& operator ++ ( ) {

			if ( ++piece < pieces )
				return *this;

			if ( at < count ) {

				const input_event& change = events [ at ];
				uint32_t bit = change.action < LATHE_INPUT_NO_ACTION ? 1u << change.action : 0u;

				whole.pressed = change.down != 0 ? bit : 0u;
				whole.released = change.down != 0 ? 0u : bit;
				whole.buttons = ( whole.buttons | whole.pressed ) & ~whole.released;
				whole.move = change.move;
				whole.aim = change.aim;
				whole.from = change.fraction;

			}

			at++;

			if ( at <= count )
				enter ( );

			return *this;

		}

		bool operator != ( const stretch_walk& other ) const {

			return at != other.at;

		}

	};

	struct stretches {

		stretch_walk first;

		template < typename given_input >
		stretches ( const given_input& given, double seconds ) {

			first.events = given.events;
			first.count = given.event_count < LATHE_INPUT_EVENTS ? given.event_count : LATHE_INPUT_EVENTS;
			first.step = seconds;
			first.aim_end = given.aim;
			first.whole.move = given.start_move;
			first.whole.aim = given.start_aim;
			first.whole.buttons = given.start_buttons;
			first.enter ( );

		}

		stretch_walk begin ( ) const {

			return first;

		}

		stretch_walk end ( ) const {

			stretch_walk made;

			made.at = first.count + 1;

			return made;

		}

	};

	inline void walker_steer ( walker& who, const input& given, double step, uint32_t jump, uint32_t crouch = 0, uint32_t drop = 0 ) {

		vector2 before;

		who.order_count = 0;

		for ( stretch part : stretches ( given, step ) ) {

			bool turned = part.from > 0.0f && ( part.pressed | part.released ) == 0 && part.move.x == before.x && part.move.y == before.y;

			if ( who.order_count + ( turned ? given.event_count : 0 ) >= LATHE_WALKER_ORDERS )
				continue;

			float yaw = part.aim_at ( 0.5f ).x;
			float s = sin ( yaw );
			float c = cos ( yaw );
			walker_order& made = who.orders [ who.order_count++ ];

			made.wish = { part.move.x * c - part.move.y * s, ( part.buttons & jump ? 1.0f : 0.0f ) - ( part.buttons & crouch ? 1.0f : 0.0f ), part.move.x * s + part.move.y * c };
			made.at = part.from;
			made.keys = ( part.pressed & jump ? WALKER_JUMP : 0u ) | ( part.buttons & crouch ? WALKER_CROUCH : 0u ) | ( part.buttons & drop ? WALKER_DROP : 0u );
			before = part.move;

		}

	}

	struct controls {

		context* at = nullptr;

		void context_on ( const char* name, bool on = true ) const {

			if ( at->calls->control_context )
				at->calls->control_context ( at, name, on );

		}

		control read ( const char* action, int32_t player = 0 ) const {

			control made;

			if ( at->calls->control_read )
				at->calls->control_read ( at, action, player, &made );

			return made;

		}

		void shake ( float low, float high, float seconds, bool fade = true, int32_t pad = -1 ) const {

			pad_shake made { low, high, seconds, pad, fade };

			if ( at->calls->control_shake )
				at->calls->control_shake ( at, &made );

		}

		bool key ( const char* name ) const {

			return at->calls->control_down && at->calls->control_down ( at, name, false );

		}

		bool mouse ( const char* name ) const {

			return at->calls->control_down && at->calls->control_down ( at, name, true );

		}

		pad_look pad ( int32_t which = 0 ) const {

			pad_look made;

			if ( at->calls->control_pad )
				at->calls->control_pad ( at, which, &made );

			return made;

		}

		screen_look screen ( ) const {

			screen_look made;

			if ( at->calls->control_screen )
				at->calls->control_screen ( at, &made );

			return made;

		}

		void light ( const vector3& color, int32_t pad = -1 ) const {

			if ( at->calls->control_light )
				at->calls->control_light ( at, &color, pad );

		}

		void trigger ( const pad_trigger& one ) const {

			if ( at->calls->control_trigger )
				at->calls->control_trigger ( at, &one );

		}

		void force ( const pad_force& one ) const {

			if ( at->calls->control_force )
				at->calls->control_force ( at, &one );

		}

		phone_place place ( ) const {

			phone_look made;

			if ( at->calls->control_phone )
				at->calls->control_phone ( at, PHONE_PLACE, &made );

			return made.place;

		}

		phone_heading heading ( ) const {

			phone_look made;

			if ( at->calls->control_phone )
				at->calls->control_phone ( at, PHONE_HEADING, &made );

			return made.heading;

		}

		int32_t pad_of ( int32_t player ) const {

			return at->calls->control_seat ? at->calls->control_seat ( at, player, false ) : -1;

		}

		void leave ( int32_t player ) const {

			if ( at->calls->control_seat )
				at->calls->control_seat ( at, player, true );

		}

	};

	struct replay {

		context* at = nullptr;

		void mark ( const char* name, float before = 5.0f, float after = 3.0f ) const {

			if ( at->calls->replay_mark )
				at->calls->replay_mark ( at, name, before, after );

		}

	};

}