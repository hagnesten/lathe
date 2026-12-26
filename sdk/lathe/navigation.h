#pragma once

#include "basics.h"
#include "assets.h"

#define LATHE_NAV_KINDS 16
#define LATHE_NAV_LEAPS 4

namespace lathe {

	enum nav_mesh_3d_from : uint32_t {

		NAV_MESH_3D_SCENE = 0,
		NAV_MESH_3D_CHILDREN = 1,
		NAV_MESH_3D_STILL = 2

	};

	struct nav_mesh_3d {

		float agent_radius = 0.4f;
		float agent_height = 2.0f;
		float climb = 0.4f;
		float slope = 45.0f;
		float cell_size = 0.2f;
		int32_t tile_cells = 64;
		uint32_t from = NAV_MESH_3D_SCENE;
		uint32_t layers = 0xFFFFFFFFu;
		float around = 0.0f;
		int32_t a_tick = 4;
		uint64_t built = 0;
		buffer < uint8_t > baked;

	};

	enum nav_way : uint32_t {

		NAV_WAY_WALK = 0,
		NAV_WAY_JUMP = 1,
		NAV_WAY_DROP = 2,
		NAV_WAY_CLIMB = 3

	};

	struct nav_leap {

		uint32_t way = NAV_WAY_WALK;
		float across = 2.0f;
		float up = 1.0f;
		float down = 1.0f;
		float every = 1.0f;
		float cost = 1.0f;

	};

	struct nav_leaps_3d {

		nav_leap kinds [ LATHE_NAV_LEAPS ] = { { NAV_WAY_JUMP, 2.0f, 0.5f, 1.5f, 1.0f, 1.5f }, { NAV_WAY_DROP, 0.6f, 0.0f, 4.0f, 1.0f, 1.5f }, { }, { } };

	};

	enum nav_agent_3d_state : uint32_t {

		NAV_AGENT_IDLE = 0,
		NAV_AGENT_MOVING = 1,
		NAV_AGENT_ARRIVED = 2,
		NAV_AGENT_BLOCKED = 3

	};

	struct nav_agent_3d {

		vector3 target;
		bool going = false;
		bool face = true;
		bool more = false;
		bool spare [ 1 ] = { };
		float speed = 3.5f;
		float acceleration = 8.0f;
		float radius = 0.4f;
		float height = 2.0f;
		float stopping = 0.1f;
		float lift = 0.0f;
		float ahead = 0.0f;
		float room = 0.1f;
		uint32_t state = NAV_AGENT_IDLE;
		int32_t corner = 0;
		vector3 velocity;
		vector3 planned;
		entity mesh;
		uint32_t priced = 0;
		uint32_t leap = NAV_WAY_WALK;
		buffer < vector3 > path;

	};

	struct nav_flyer_3d {

		vector3 target;
		bool going = false;
		bool face = true;
		bool spare [ 2 ] = { };
		float speed = 6.0f;
		float acceleration = 12.0f;
		float radius = 0.4f;
		float stopping = 0.1f;
		float cell = 1.0f;
		float reach = 20.0f;
		uint32_t layers = 0xFFFFFFFFu;
		uint32_t state = NAV_AGENT_IDLE;
		int32_t corner = 0;
		float wait = 0.0f;
		vector3 velocity;
		vector3 planned;
		buffer < vector3 > path;

	};

	struct nav_agent_2d {

		vector2 target;
		bool going = false;
		bool face = false;
		bool diagonal = true;
		bool spare [ 1 ] = { };
		float speed = 4.0f;
		float acceleration = 0.0f;
		float stopping = 0.05f;
		uint32_t state = NAV_AGENT_IDLE;
		int32_t corner = 0;
		vector2 velocity;
		vector2 planned;
		entity map;
		uint64_t seen = 0;
		buffer < vector2 > path;

	};

	struct nav_area_3d {

		vector3 size = { 1.0f, 1.0f, 1.0f };
		float cost = 2.0f;
		bool blocked = false;
		bool spare [ 3 ] = { };
		uint32_t kind = 0;

	};

	struct nav_costs_3d {

		float leaps [ LATHE_NAV_LEAPS ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float costs [ LATHE_NAV_KINDS ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

		void set ( int32_t kind, float cost ) {

			if ( kind >= 0 && kind < LATHE_NAV_KINDS )
				costs [ kind ] = cost;

		}

		void close ( int32_t kind ) {

			set ( kind, 0.0f );

		}

	};

	struct nav_link_3d {

		vector3 end = { 0.0f, 0.0f, 2.0f };
		float cost = 1.0f;
		bool both_ways = true;
		bool spare [ 3 ] = { };
		uint32_t way = NAV_WAY_WALK;

	};

	enum mind_answer : uint32_t {

		MIND_RUNNING = 0,
		MIND_DONE = 1,
		MIND_FAILED = 2

	};

	struct nav_spot {

		text kind;
		float radius = 0.6f;
		float rest = 0.0f;
		float left = 0.0f;
		bool open = true;
		bool spare [ 3 ] = { };
		entity holder;

		bool free ( ) const {

			return open && !holder.valid ( ) && !( left > 0.0f );

		}

		bool take ( entity who ) {

			if ( holder == who )
				return who.valid ( );

			if ( !free ( ) || !who.valid ( ) )
				return false;

			holder = who;

			return true;

		}

		void leave ( ) {

			left = holder.valid ( ) ? rest : left;
			holder = entity ( );

		}

	};

	enum sense_how : uint32_t {

		SENSE_NOTHING = 0,
		SENSE_SEEN = 1,
		SENSE_HEARD = 2,
		SENSE_REMEMBERED = 3

	};

	struct sensed {

		entity who;
		vector3 place;
		uint32_t how = SENSE_NOTHING;
		float since = 0.0f;
		float seconds = 0.0f;

	};

	struct senses {

		bool on = true;
		bool leads = true;
		bool flat = false;
		bool spare [ 1 ] = { };
		float sight = 20.0f;
		float angle = 2.0943951f;
		float around = 1.5f;
		float hearing = 1.0f;
		float memory = 10.0f;
		float height = 1.6f;
		float every = 0.2f;
		float waited = 0.0f;
		uint32_t layers = 0xFFFFFFFFu;
		uint32_t groups = 0xFFFFFFFFu;
		uint32_t how = SENSE_NOTHING;
		entity who;
		vector3 place;
		float since = 0.0f;
		buffer < sensed > known;

	};

	struct noticed {

		uint32_t groups = 1;
		float height = 1.0f;
		float ease = 1.0f;

	};

	struct noise_made {

		vector3 place;
		float range = 15.0f;
		entity who;
		uint32_t groups = 1;
		uint32_t spare = 0;

	};

	struct mind {

		text file;
		bool thinking = true;
		bool spare [ 3 ] = { };
		float every = 0.1f;
		float waited = 0.0f;
		uint32_t acts [ 4 ] = { };
		uint32_t answers [ 4 ] = { };
		float times [ 4 ] = { };
		vector3 goal;
		entity about;
		uint32_t keys [ 16 ] = { };
		float values [ 16 ] = { };
		buffer < uint8_t > state;

		int32_t act ( const char* name ) const {

			uint32_t key = event_key ( name );

			for ( int32_t i = 0; key != 0 && i < 4; i++ )
				if ( acts [ i ] == key )
					return i;

			return -1;

		}

		bool doing ( const char* name ) const {

			int32_t at = act ( name );

			return at >= 0 && answers [ at ] == MIND_RUNNING;

		}

		bool began ( const char* name ) const {

			int32_t at = act ( name );

			return at >= 0 && times [ at ] == 0.0f;

		}

		float seconds ( const char* name ) const {

			int32_t at = act ( name );

			return at >= 0 ? times [ at ] : 0.0f;

		}

		void done ( const char* name ) {

			int32_t at = act ( name );

			if ( at >= 0 )
				answers [ at ] = MIND_DONE;

		}

		void failed ( const char* name ) {

			int32_t at = act ( name );

			if ( at >= 0 )
				answers [ at ] = MIND_FAILED;

		}

		bool set ( const char* fact, float value ) {

			uint32_t key = event_key ( fact );
			int32_t at = -1;

			for ( int32_t i = 0; i < 16 && at < 0; i++ )
				if ( keys [ i ] == key )
					at = i;

			for ( int32_t i = 0; i < 16 && at < 0; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( key == 0 || at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = value;

			return true;

		}

		float get ( const char* fact, float fallback = 0.0f ) const {

			uint32_t key = event_key ( fact );

			for ( int32_t i = 0; key != 0 && i < 16; i++ )
				if ( keys [ i ] == key )
					return values [ i ];

			return fallback;

		}

	};

	struct deed_sent {

		uint32_t word = 0;
		float value = 0.0f;
		entity from;

	};

	struct deeds {

		text file;
		bool running = true;
		bool spare [ 3 ] = { };
		uint32_t keys [ 16 ] = { };
		float values [ 16 ] = { };
		uint32_t unused = 0;
		buffer < uint8_t > state;

		int32_t find ( const char* value ) const {

			uint32_t key = event_key ( value );

			for ( int32_t i = 0; key != 0 && i < 16; i++ )
				if ( keys [ i ] == key )
					return i;

			return -1;

		}

		bool has ( const char* value ) const {

			return find ( value ) >= 0;

		}

		float get ( const char* value, float fallback = 0.0f ) const {

			int32_t at = find ( value );

			return at >= 0 ? values [ at ] : fallback;

		}

		bool set ( const char* value, float to ) {

			uint32_t key = event_key ( value );
			int32_t at = find ( value );

			for ( int32_t i = 0; i < 16 && at < 0; i++ )
				if ( keys [ i ] == 0 )
					at = i;

			if ( key == 0 || at < 0 )
				return false;

			keys [ at ] = key;
			values [ at ] = to;

			return true;

		}

	};

	enum class way_kind : uint32_t {

		PATH,
		NEAREST,
		STRAIGHT

	};

	struct way_ask {

		way_kind kind = way_kind::PATH;
		vector3 from;
		vector3 to;
		float radius = 0.4f;
		float height = 2.0f;
		entity who;
		entity mesh;

	};

	struct way_found {

		bool found = false;
		float length = 0.0f;
		int32_t corners = 0;
		vector3 at;

	};

}