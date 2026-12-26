#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sdk/lathe/lathe.h"
#include "play/cels/shelf/shelf.h"
#include "world/world/world.h"

#define CEL_EVENTS_MOST 64
#define CEL_PARENTS_MOST 64
#define CEL_RADIANS 0.017453292519943f

namespace play {

	struct cel_moment {

		uint32_t key = 0;
		float time = 0.0f;
		bool ended = false;

	};

	void cel_tick ( world::world& in, float step );

	int32_t cel_place ( const cel_clip& clip, float time );

	float cel_advance ( const cel_clip& clip, float time, float gone, stock::list < cel_moment >& out );

	void cel_moments ( const cel_clip& clip, float from, float to, stock::list < cel_moment >& out );

	bool cel_show ( world::world& in, world::entity one );

	void cel_show_all ( world::world& in );

	const cel_look* cel_worn ( const world::world& in, world::entity one, const cel_sheet& from, const lathe::cels_2d& held );

	void cel_dress ( world::world& in, const cel_sheet& from, const cel_clip* clip, const cel_look* look, float time, lathe::sprite_2d& shown );

	void cel_edges ( world::world& in, world::entity one, const cel_sheet& from, lathe::vector2 size, lathe::sprite_2d& shown );

	void cel_outline ( world::world& in, world::entity one, const cel_sheet& from, const lathe::sprite_2d& shown );

	void cel_text_set ( world::world& in, lathe::text& into, const stock::text& letters );

	void cel_fit ( const cel_sheet& from, int32_t frame, lathe::sprite_2d& shown );

	bool cel_window ( const world::world& in, world::entity one, float* window );

	bool cel_cut ( const cel_sheet& from, uint32_t frame, float* window );

	bool cel_blending ( const world::world& in, world::entity one );

	void cel_fade ( const cel_clip* old, lathe::cels_2d& held, float step );

	bool cel_leaving ( const world::world& in, world::entity one, lathe::sprite_2d& shown, float* window, float& under, float& over );

	void cel_pegs ( world::world& in );

	void cel_peg ( world::world& in, world::entity one );

	bool cel_point_of ( const world::world& in, world::entity one, const char* name, stock::vector2& at, float& turn );

}