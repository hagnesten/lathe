#pragma once

#include "basics.h"
#include "assets.h"
#include "graphics.h"

namespace lathe {

	struct model_3d {

		text path;

	};

	struct animation_3d {

		text clip;
		float time = 0.0f;
		float speed = 1.0f;
		float start = 0.0f;
		bool loop = true;
		bool playing = true;
		bool spare [ 2 ] = { };

	};

	struct bone_2d {

		float length = 1.0f;
		vector2 rest_position;
		float rest_angle = 0.0f;
		vector2 rest_scale = { 1.0f, 1.0f };

	};

	struct skin_2d {

		entity bones [ 8 ];
		buffer < uint8_t > weights;
		buffer < uint8_t > binds;
		uint32_t columns = 1;
		uint32_t rows = 1;
		buffer < uint8_t > mesh;

	};

	struct morph_2d {

		buffer < uint8_t > shapes;
		text names;
		float amount = 1.0f;
		uint32_t spare = 0;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	enum ik_2d_kind : uint32_t {

		IK_2D_TWO_BONE = 0,
		IK_2D_CCD = 1

	};

	struct ik_2d {

		entity target;
		uint32_t kind = IK_2D_TWO_BONE;
		uint32_t chain = 2;
		uint32_t iterations = 10;
		float weight = 1.0f;
		int32_t order = 0;
		bool flip = false;
		bool spare [ 3 ] = { };

	};

	struct clip_2d {

		buffer < uint8_t > tracks;
		text names;
		float length = 1.0f;
		float rate = 30.0f;
		bool loop = true;
		bool spare [ 7 ] = { };

	};

	struct animator_2d {

		entity clip;
		entity next;
		float time = 0.0f;
		float speed = 1.0f;
		float next_time = 0.0f;
		float fade = 0.25f;
		float faded = 0.0f;
		bool playing = true;
		bool spare [ 3 ] = { };

	};

	struct animation_event_2d {

		entity who;
		entity clip;
		uint32_t key = 0;
		float time = 0.0f;

	};

	struct skeleton_3d {

		buffer < uint8_t > pose;
		buffer < uint8_t > before;
		uint32_t joints = 0;
		uint32_t weights = 0;
		vector3 moved;
		uint32_t spare = 0;

	};

	struct animator_3d {

		text machine;
		text clip;
		text next;
		float time = 0.0f;
		float speed = 1.0f;
		float next_time = 0.0f;
		float fade = 0.25f;
		float faded = 0.0f;
		bool loop = true;
		bool playing = true;
		bool root_motion = false;
		bool spare = false;
		uint32_t keys [ 16 ] = { };
		float values [ 16 ] = { };
		buffer < uint8_t > state;

		void set ( const char* name, float value ) {

			uint32_t key = event_key ( name );

			for ( int32_t i = 0; i < 16; i++ ) {

				if ( keys [ i ] == key ) {

					values [ i ] = value;

					return;

				}

			}

			for ( int32_t i = 0; i < 16; i++ ) {

				if ( keys [ i ] == 0 ) {

					keys [ i ] = key;
					values [ i ] = value;

					return;

				}

			}

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			uint32_t key = event_key ( name );

			for ( int32_t i = 0; i < 16; i++ )
				if ( keys [ i ] == key )
					return values [ i ];

			return fallback;

		}

		void fire ( const char* name ) {

			set ( name, 1.0f );

		}

	};

	struct gesture_3d {

		uint32_t gesture = 0;
		uint32_t section = 0;
		uint32_t next = 0;
		float speed = 1.0f;
		bool start = true;
		bool playing = false;
		bool ending = false;
		bool spare = false;
		float weight = 0.0f;
		float time = 0.0f;
		uint32_t now_gesture = 0;
		uint32_t now_section = 0;
		uint32_t left_gesture = 0;
		uint32_t left_section = 0;
		float left_time = 0.0f;
		float faded = 0.0f;

		void play ( const char* name, const char* from = "" ) {

			gesture = event_key ( name );
			section = from && from [ 0 ] ? event_key ( from ) : 0;
			next = 0;
			start = true;

		}

		void then ( const char* name ) {

			next = event_key ( name );

		}

		void stop ( ) {

			start = false;
			playing = false;

		}

		bool is_playing ( ) const {

			return playing || start;

		}

	};

	enum arrive_3d_turn : uint32_t {

		ARRIVE_3D_KEEP = 0,
		ARRIVE_3D_FACE = 1,
		ARRIVE_3D_MATCH = 2

	};

	struct arrive_3d {

		entity target;
		vector3 place;
		float gap = 0.0f;
		uint32_t turn = ARRIVE_3D_FACE;
		bool active = true;
		bool move = true;
		bool spare [ 2 ] = { };

	};

	struct stepped_3d {

		float rate = 12.0f;
		float start = 0.0f;
		buffer < uint8_t > held;
		text materials;

	};

	struct morph_3d {

		float amount = 1.0f;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	struct animation_event_3d {

		entity who;
		uint32_t clip = 0;
		uint32_t key = 0;
		float time = 0.0f;
		uint32_t spare = 0;

	};

	enum ik_3d_kind : uint32_t {

		IK_3D_TWO_BONE = 0,
		IK_3D_AIM = 1,
		IK_3D_LOOK = 2,
		IK_3D_BODY = 3,
		IK_3D_HOLD = 4

	};

	struct ik_3d {

		uint32_t kind = IK_3D_TWO_BONE;
		uint32_t spare = 0;
		text joint;
		entity target;
		vector3 offset;
		vector3 pole;
		vector3 axis = { 0.0f, 0.0f, 1.0f };
		float weight = 1.0f;
		uint32_t chain = 1;
		float weights [ 8 ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
		float limit = 0.0f;
		int32_t order = 0;
		uint32_t padding = 0;

	};

	struct feet_3d {

		text left;
		text right;
		float height = 0.0f;
		float above = 0.5f;
		float reach = 0.6f;
		uint32_t layers = 0xFFFFFFFFu;
		float weight = 1.0f;
		vector3 pole = { 0.0f, 0.0f, 1.0f };
		bool hips = true;
		bool spare [ 7 ] = { };

	};

	struct pace_3d {

		float near = 10.0f;
		float far = 50.0f;
		int32_t slowest = 8;
		int32_t every = 0;
		int32_t since = 0;
		int32_t span = 0;
		int32_t passed = 0;
		float shown = 1.0f;

	};

	struct pace_budget {

		int32_t joints = 0;

	};

	struct legs_3d {

		text feet;
		int32_t groups = 2;
		float stride = 0.0f;
		float lift = 0.0f;
		float time = 0.25f;
		float above = 0.0f;
		float reach = 0.0f;
		uint32_t layers = 0xFFFFFFFFu;
		float ride = 1.0f;
		float tilt = 1.0f;
		float settle = 0.15f;
		float weight = 1.0f;
		vector3 pole;
		buffer < uint8_t > state;

	};

	enum tie_3d_kind : uint32_t {

		TIE_3D_FOLLOW = 0,
		TIE_3D_POINT = 1,
		TIE_3D_TWIST = 2

	};

	struct tie_3d {

		uint32_t kind = TIE_3D_FOLLOW;
		int32_t order = 0;
		text joint;
		text source;
		entity target;
		vector3 offset;
		vector3 turned;
		vector3 across = { 1.0f, 1.0f, 1.0f };
		float turn = 1.0f;
		vector3 axis = { 0.0f, 0.0f, 1.0f };
		vector3 up = { 0.0f, 1.0f, 0.0f };
		float weight = 1.0f;
		bool keep = true;
		bool spare [ 3 ] = { };

	};

	struct rig_3d {

		text rig;
		float weight = 1.0f;
		uint32_t spare = 0;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	struct stances_3d {

		text stances;
		float weight = 1.0f;
		uint32_t spare = 0;
		uint32_t keys [ 64 ] = { };
		float values [ 64 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 64; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool set ( const char* name, float value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 64; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* name, float fallback = 0.0f ) const {

			int32_t at = find ( event_key ( name ) );

			return at < 0 ? fallback : values [ at ];

		}

		void clear ( const char* name ) {

			int32_t at = find ( event_key ( name ) );

			if ( at < 0 )
				return;

			keys [ at ] = 0;
			values [ at ] = 0.0f;

		}

	};

	struct wear_3d {

		uint32_t keys [ 32 ] = { };
		uint32_t values [ 32 ] = { };

		int32_t find ( uint32_t key ) const {

			for ( int32_t i = 0; key != 0 && i < 32; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool put ( const char* name, uint32_t value ) {

			uint32_t key = event_key ( name );
			int32_t at = find ( key );

			for ( int32_t i = 0; at < 0 && i < 32; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		bool wear ( const char* slot, const char* choice ) {

			return put ( slot, choice && choice [ 0 ] ? event_key ( choice ) : 0 );

		}

		bool shape ( const char* name, float value ) {

			return put ( name, __builtin_bit_cast ( uint32_t, value ) );

		}

		bool tint ( const char* name, uint32_t color ) {

			return put ( name, color );

		}

	};

	struct rove_3d {

		text rove;
		vector3 wanted;
		float waited = 0.0f;
		float cost = 0.0f;
		uint32_t spare = 0;

	};

	struct sway_3d {

		text joint;
		float pull = 3.0f;
		float damping = 0.5f;
		float air = 0.1f;
		float gravity = 0.0f;
		float limit = 1.0f;
		float weight = 1.0f;
		int32_t order = 0;
		bool clear = true;
		bool spare [ 3 ] = { };
		buffer < uint8_t > state;

	};

	struct liquid_3d {

		float fill = 0.5f;
		float sway = 1.0f;
		float pace = 2.0f;
		float damping = 0.15f;
		vector4 top = { 1.0f, 1.0f, 1.0f, 0.25f };
		buffer < uint8_t > state;

	};

	struct lit_3d {

		uint32_t layers = 1;

	};

	struct ragdoll_3d {

		bool active = false;
		bool ragdolled = false;
		bool spare [ 2 ] = { };
		float recover = 0.5f;
		float faded = 0.5f;
		float mass = 70.0f;
		uint32_t layer = 31;
		float react = 5.0f;
		float stiffness = 80.0f;
		float damping = 12.0f;
		text description;
		buffer < uint8_t > state;
		buffer < uint8_t > back;
		buffer < uint8_t > reaction;
		float muscle = 0.0f;
		float carry = 0.0f;

	};

	struct hit_3d {

		entity who;
		vector3 point;
		vector3 impulse;

	};

}