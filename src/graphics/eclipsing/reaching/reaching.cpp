#include "graphics/eclipsing/reaching/reaching.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shadows/shadows.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void graphics::reaching_view ( mesh_drawer& drawer, const float* view_projection, const double* origin, bool alone ) {

	reach_state& state = drawer.reaching;
	const float nowhere [ 3 ] = { };
	float wider [ 16 ];
	solid_cut cut;

	reaching_end ( drawer );
	state.on = alone && drawer.rules.wants ( cull_rule::SHADOWS );
	state.lamps = alone;
	stock::bytes_copy ( wider, view_projection, 64 );

	for ( int32_t i = 0; i < 4; i++ ) {

		wider [ i * 4 ] *= REACHING_WIDER;
		wider [ i * 4 + 1 ] *= REACHING_WIDER;

	}

	batches_cut ( wider, nowhere, 1.0f, cut );
	stock::bytes_copy ( state.sides, cut.planes, 64 );
	stock::bytes_copy ( state.sides [ 4 ], cut.planes [ 5 ], 16 );
	state.view = stock::hash_bytes ( state.sides, sizeof ( state.sides ), stock::hash_bytes ( origin, 24, 1 ) );

}

void graphics::reaching_sun ( mesh_drawer& drawer, const mesh_light& light, int32_t ring ) {

	reach_state& state = drawer.reaching;
	solid_beyond& into = state.beyond;
	float span = shadows_ring_span ( light, ring );
	float spare = light.sun_wide > 0.0f ? span * REACHING_SOFT * 2.0f : 0.0f;

	spare += span * 2.0f * REACHING_TEXELS / static_cast < float > ( stock::max ( light.ring_size, 1 ) );
	into.count = 0;

	for ( const float* side : state.sides ) {

		if ( side [ 0 ] * light.sun [ 0 ] + side [ 1 ] * light.sun [ 1 ] + side [ 2 ] * light.sun [ 2 ] > 0.0f )
			continue;

		float* made = into.planes [ into.count++ ];

		stock::bytes_copy ( made, side, 16 );
		made [ 3 ] += spare;

	}

}

void graphics::reaching_lamp ( mesh_drawer& drawer, const mesh_lamp& lamp, int32_t side ) {

	reach_state& state = drawer.reaching;
	solid_beyond& into = state.beyond;
	float spare = lamp.range * REACHING_TEXELS / static_cast < float > ( stock::max ( side, 1 ) );

	into.count = 0;

	if ( lamp.wide > 0.0f || lamp.kind == MESH_LAMP_PANEL )
		return;

	for ( const float* plane : state.sides ) {

		if ( plane [ 0 ] * lamp.position [ 0 ] + plane [ 1 ] * lamp.position [ 1 ] + plane [ 2 ] * lamp.position [ 2 ] + plane [ 3 ] + spare < 0.0f )
			continue;

		float* made = into.planes [ into.count++ ];

		stock::bytes_copy ( made, plane, 16 );
		made [ 3 ] += spare;

	}

}

void graphics::reaching_end ( mesh_drawer& drawer ) {

	drawer.reaching.on = false;
	drawer.reaching.lamps = false;
	drawer.reaching.beyond.count = 0;
	drawer.reaching.beyond.told = drawer.reaching.told;
	drawer.reaching.told [ 0 ] = 0;
	drawer.reaching.told [ 1 ] = 0;
	drawer.repeats.cut.beyond = nullptr;

}

bool graphics::reaching_face ( const mesh_drawer& drawer, const mesh_lamp& lamp, int32_t face, int32_t side ) {

	const reach_state& state = drawer.reaching;

	if ( !state.on || lamp.kind == MESH_LAMP_SPOT || lamp.wide > 0.0f || lamp.kind == MESH_LAMP_PANEL )
		return true;

	int32_t axis = face / 2;
	float spare = lamp.range * REACHING_TEXELS / static_cast < float > ( stock::max ( side, 1 ) );

	for ( const float* plane : state.sides ) {

		float middle = plane [ 0 ] * lamp.position [ 0 ] + plane [ 1 ] * lamp.position [ 1 ] + plane [ 2 ] * lamp.position [ 2 ] + plane [ 3 ] + spare;
		float most = ( face % 2 == 0 ? plane [ axis ] : -plane [ axis ] ) + stock::abs ( plane [ ( axis + 1 ) % 3 ] ) + stock::abs ( plane [ ( axis + 2 ) % 3 ] );

		if ( middle + stock::max ( most, 0.0f ) * lamp.range < 0.0f )
			return false;

	}

	return true;

}

bool graphics::reaching_fresh ( mesh_drawer& drawer, shadow_kept& held, uint64_t key ) {

	reach_state& state = drawer.reaching;
	bool again = held.asked == key;

	held.asked = key;

	if ( held.drawn == key || ( state.on && held.part == key && held.view == state.view ) )
		return true;

	drawer.repeats.cut.beyond = state.on && !again && state.beyond.count > 0 ? &state.beyond : nullptr;
	held.drawn = 0;
	held.part = 0;

	return false;

}

void graphics::reaching_told ( const mesh_drawer& drawer, shadow_kept& held, uint64_t key ) {

	bool part = drawer.repeats.cut.beyond != nullptr;

	held.drawn = part ? 0 : key;
	held.part = part ? key : 0;
	held.view = drawer.reaching.view;

}

float graphics::reaching_share ( const float* view_projection, const float* eye, float pixels_high, const mesh_lamp& lamp ) {

	const float* m = view_projection;

	if ( m [ 3 ] * m [ 3 ] + m [ 7 ] * m [ 7 ] + m [ 11 ] * m [ 11 ] < 1.0e-6f )
		return 1.0f;

	float up = stock::sqrt ( m [ 1 ] * m [ 1 ] + m [ 5 ] * m [ 5 ] + m [ 9 ] * m [ 9 ] );
	float away = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		away += ( lamp.position [ c ] - eye [ c ] ) * ( lamp.position [ c ] - eye [ c ] );

	float pixels = lamp.range * up * pixels_high * 0.5f / stock::max ( stock::sqrt ( away ), 0.001f );
	float share = stock::clamp ( ( pixels - REACHING_FADED ) / ( REACHING_WHOLE - REACHING_FADED ), 0.0f, 1.0f );

	return share * share * ( 3.0f - 2.0f * share );

}

void graphics::reaching_lamps ( mesh_drawer& drawer, const float* view_projection, const float* eye, float pixels_high, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	bool leaves = drawer.reaching.lamps && drawer.rules.wants ( cull_rule::LAMPS );
	bool fades = drawer.rules.wants ( cull_rule::FADING );
	int32_t total = light.lamps.count ( );
	int32_t kept = 0;

	if ( total == 0 || ( !leaves && !fades ) )
		return;

	const shroud* hides = nullptr;

	if ( leaves && light.output == MESH_OUTPUT_LIT ) {

		drawer.way = sampling_way::PLAIN;
		batches_cut ( view_projection, eye, pixels_high, drawer.repeats.cut );
		meshes_shroud ( drawer, view_projection, eye, light, standing, items, count );
		hides = drawer.repeats.cut.hides;
		drawer.repeats.cut.hides = nullptr;

	}

	for ( int32_t i = 0; i < total; i++ ) {

		mesh_lamp& lamp = light.lamps [ i ];
		float reach = lamp.range * 1.002f + 0.001f;
		float share = fades ? reaching_share ( view_projection, eye, pixels_high, lamp ) : 1.0f;
		bool seen = share > 0.0f;

		for ( const float* side : drawer.reaching.sides )
			seen = seen && ( !leaves || side [ 0 ] * lamp.position [ 0 ] + side [ 1 ] * lamp.position [ 1 ] + side [ 2 ] * lamp.position [ 2 ] + side [ 3 ] >= -reach );

		if ( !seen || ( hides && shrouding_hides ( *hides, lamp.position, reach ) ) )
			continue;

		for ( float& c : lamp.color )
			c *= share;

		if ( kept != i )
			light.lamps [ kept ] = lamp;

		kept++;

	}

	light.lamps.cut ( kept );
	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::LAMPS ) ] += total;
	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::LAMPS_LEFT ) ] += total - kept;

}