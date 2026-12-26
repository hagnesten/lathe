#include "graphics/rations/rations.h"
#include "graphics/meshes/meshes.h"
#include "graphics/batches/batches.h"
#include "graphics/materials/materials.h"
#include "graphics/modeling/modeling.h"
#include "graphics/notes/notes.h"
#include "gpu/resources/resources.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t graphics::rations_budget ( const mesh_drawer& drawer ) {

	int32_t asked = drawer.rules.pictures;
	int32_t squeezed = drawer.rations.squeezed;

	return squeezed <= 0 ? asked : asked <= 0 ? squeezed : stock::min ( asked, squeezed );

}

void graphics::rations_squeeze ( mesh_drawer& drawer ) {

	int32_t refused = gpu::memory_used ( drawer.on ).refused;
	int64_t bytes = 0;

	if ( refused == drawer.rations.refused )
		return;

	drawer.rations.refused = refused;

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.uploaded && one.ration.levels > 0 )
			bytes += rations_bytes ( one.ration, one.fewer );

	drawer.rations.squeezed = stock::max ( static_cast < int32_t > ( bytes / RATIONS_MEGABYTE * 3 / 4 ), RATIONS_SQUEEZED_LEAST );
	notes_say ( drawer.said, stock::writer ( ).add ( "the graphics card is out of memory; pictures of materials are held to " ).number ( drawer.rations.squeezed ).add ( " MB" ).take ( ) );

}

float graphics::rations_level ( const ration_ask& of ) {

	float side = static_cast < float > ( stock::max ( of.width, of.height ) );

	if ( of.across >= side )
		return 0.0f;

	return stock::log2 ( side / stock::max ( of.across, 1.0f ) );

}

int32_t graphics::rations_last ( const ration_ask& of ) {

	int32_t last = stock::clamp ( of.least, 0, stock::max ( of.levels - 1, 0 ) );

	while ( last + 1 < of.levels && stock::max ( gpu::texture_mip_size ( of.width, last + 1 ), gpu::texture_mip_size ( of.height, last + 1 ) ) >= RATIONS_SIDE )
		last++;

	return last;

}

int32_t graphics::rations_first ( const ration_ask& of, float blur ) {

	return stock::clamp ( static_cast < int32_t > ( rations_level ( of ) + blur ), stock::min ( of.least, rations_last ( of ) ), rations_last ( of ) );

}

int64_t graphics::rations_bytes ( const ration_ask& of, int32_t first ) {

	int64_t made = 0;

	for ( int32_t level = first; level < of.levels; level++ )
		made += gpu::format_area_bytes ( of.pixels, gpu::texture_mip_size ( of.width, level ), gpu::texture_mip_size ( of.height, level ) );

	return made;

}

int32_t graphics::rations_next ( const ration_ask* asks, int32_t count, int64_t before ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < count; i++ )
		if ( asks [ i ].used < before && ( best < 0 || asks [ i ].used > asks [ best ].used ) )
			best = i;

	return best;

}

graphics::ration_total graphics::rations_share ( ration_ask* asks, int32_t count, int64_t budget ) {

	int32_t low = 0;
	int32_t high = RATIONS_BLUR_MOST * RATIONS_STEPS;
	ration_total made;

	for ( int32_t i = 0; i < count; i++ )
		made.whole += rations_bytes ( asks [ i ], stock::min ( asks [ i ].least, rations_last ( asks [ i ] ) ) );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;
		int64_t bytes = 0;

		for ( int32_t i = 0; i < count && bytes <= budget; i++ )
			bytes += rations_bytes ( asks [ i ], rations_first ( asks [ i ], static_cast < float > ( middle ) / RATIONS_STEPS ) );

		if ( bytes <= budget )
			high = middle;
		else
			low = middle + 1;

	}

	made.blur = static_cast < float > ( low ) / RATIONS_STEPS;

	for ( int32_t i = 0; i < count; i++ ) {

		ration_ask& one = asks [ i ];

		one.given = rations_first ( one, made.blur );

		if ( one.had == one.given + 1 && rations_level ( one ) + made.blur > static_cast < float > ( one.had ) - RATIONS_LINGER )
			one.given = one.had;

		made.bytes += rations_bytes ( one, one.given );

	}

	int64_t before = 0x7fffffffffffffffll;
	int32_t next = rations_next ( asks, count, before );

	while ( next >= 0 ) {

		before = asks [ next ].used;

		for ( int32_t i = 0; i < count; i++ ) {

			ration_ask& one = asks [ i ];

			if ( one.used != before || one.had < one.least || one.had >= one.given )
				continue;

			int64_t more = rations_bytes ( one, one.had ) - rations_bytes ( one, one.given );

			if ( made.bytes + more > budget )
				continue;

			made.bytes += more;
			one.given = one.had;

		}

		next = rations_next ( asks, count, before );

	}

	return made;

}

float graphics::rations_spread ( const float* places, const float* turns, int64_t stride, const uint32_t* indices, int32_t count ) {

	double bins [ RATIONS_BINS ] = { };
	double all = 0.0;
	double seen = 0.0;

	for ( int32_t i = 0; i + 2 < count; i += 3 ) {

		const float* at [ 3 ];
		const float* flat [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			at [ k ] = reinterpret_cast < const float* > ( reinterpret_cast < const uint8_t* > ( places ) + indices [ i + k ] * stride );
			flat [ k ] = reinterpret_cast < const float* > ( reinterpret_cast < const uint8_t* > ( turns ) + indices [ i + k ] * stride );

		}

		double a [ 3 ];
		double b [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			a [ k ] = static_cast < double > ( at [ 1 ] [ k ] ) - at [ 0 ] [ k ];
			b [ k ] = static_cast < double > ( at [ 2 ] [ k ] ) - at [ 0 ] [ k ];

		}

		double x = a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ];
		double y = a [ 2 ] * b [ 0 ] - a [ 0 ] * b [ 2 ];
		double z = a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ];
		double area = stock::sqrt ( x * x + y * y + z * z );
		double laid = stock::abs ( ( static_cast < double > ( flat [ 1 ] [ 0 ] ) - flat [ 0 ] [ 0 ] ) * ( static_cast < double > ( flat [ 2 ] [ 1 ] ) - flat [ 0 ] [ 1 ] ) - ( static_cast < double > ( flat [ 2 ] [ 0 ] ) - flat [ 0 ] [ 0 ] ) * ( static_cast < double > ( flat [ 1 ] [ 1 ] ) - flat [ 0 ] [ 1 ] ) );

		if ( !( area > 1.0e-12 ) || !( laid > 1.0e-12 ) )
			continue;

		int32_t bin = static_cast < int32_t > ( stock::log2 ( area / laid ) * 0.5 * RATIONS_BINS_ONE + RATIONS_BINS / 2 );

		bins [ stock::clamp ( bin, 0, RATIONS_BINS - 1 ) ] += area;
		all += area;

	}

	if ( all <= 0.0 )
		return RATIONS_WHOLE;

	for ( int32_t i = 0; i < RATIONS_BINS; i++ ) {

		seen += bins [ i ];

		if ( seen >= all * RATIONS_COVERED )
			return stock::exp2 ( static_cast < float > ( i + 1 - RATIONS_BINS / 2 ) / RATIONS_BINS_ONE );

	}

	return RATIONS_WHOLE;

}

graphics::ration_eye graphics::rations_look ( const float* view_projection, const float* eye, float height ) {

	ration_eye made;
	float rows [ 3 ] = { };
	const int32_t from [ 3 ] = { 0, 1, 3 };

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t k = 0; k < 3; k++ )
			rows [ r ] += view_projection [ k * 4 + from [ r ] ] * view_projection [ k * 4 + from [ r ] ];

	for ( int32_t k = 0; k < 3; k++ )
		made.place [ k ] = eye [ k ];

	made.flat = rows [ 2 ] < 1.0e-12f;
	made.pixels = stock::sqrt ( rows [ 1 ] ) * height * 0.5f;

	if ( made.flat || rows [ 0 ] <= 0.0f || rows [ 1 ] <= 0.0f )
		return made;

	made.pixels *= stock::sqrt ( 1.0f + rows [ 2 ] / rows [ 0 ] + rows [ 2 ] / rows [ 1 ] ) / stock::sqrt ( rows [ 2 ] );

	return made;

}

float graphics::rations_across ( const ration_eye& eye, const float* model, const float* low, const float* high, float spread ) {

	float away [ 3 ];
	float left = 0.0f;
	float largest = 0.0f;

	if ( spread >= RATIONS_WHOLE )
		return RATIONS_WHOLE;

	for ( int32_t k = 0; k < 3; k++ ) {

		float middle = model [ 12 + k ];

		for ( int32_t axis = 0; axis < 3; axis++ )
			middle += model [ axis * 4 + k ] * ( low [ axis ] + high [ axis ] ) * 0.5f;

		away [ k ] = eye.place [ k ] - middle;

	}

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		const float* way = model + axis * 4;
		float length = stock::sqrt ( way [ 0 ] * way [ 0 ] + way [ 1 ] * way [ 1 ] + way [ 2 ] * way [ 2 ] );

		largest = stock::max ( largest, length );

		if ( length <= 0.0f )
			continue;

		float along = ( away [ 0 ] * way [ 0 ] + away [ 1 ] * way [ 1 ] + away [ 2 ] * way [ 2 ] ) / length;
		float over = stock::max ( stock::abs ( along ) - ( high [ axis ] - low [ axis ] ) * 0.5f * length, 0.0f );

		left += over * over;

	}

	return spread * largest * eye.pixels / ( eye.flat ? 1.0f : stock::max ( stock::sqrt ( left ), RATIONS_NEAR ) );

}

void graphics::rations_begin ( mesh_drawer& drawer ) {

	if ( rations_budget ( drawer ) <= 0 )
		return;

	if ( !drawer.rations.measured )
		rations_shape ( drawer );

	for ( material_slot& look : drawer.looks )
		look.across = 0.0f;

}

void graphics::rations_shape ( mesh_drawer& drawer ) {

	const solid_set& solids = drawer.solids;

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		const solid_range& whole = solids.ranges [ 0 ] [ shape ];

		drawer.rations.spreads [ shape ] = rations_spread ( solids.points [ 0 ].position, solids.points [ 0 ].uv, SOLIDS_POINT_BYTES, solids.indices.data ( ) + whole.first_index, whole.index_count );

	}

	drawer.rations.measured = true;

}

void graphics::rations_raise ( mesh_drawer& drawer, stock::name path, float across ) {

	int32_t at = materials_slot ( drawer, path );

	if ( at >= 0 )
		drawer.looks [ at ].across = stock::max ( drawer.looks [ at ].across, across );

}

float graphics::rations_item ( const mesh_drawer& drawer, const ration_eye& eye, const mesh_item& item ) {

	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };

	if ( item.sheet.get ( ) || item.ribbon_count > 0 || item.liquid || item.look >= 0 || item.animated || item.laid || item.value_count > 0 || !item.pose.empty ( ) || !item.weights.empty ( ) || !item.clip.empty ( ) )
		return RATIONS_WHOLE;

	if ( item.file.empty ( ) )
		return rations_across ( eye, item.model, low, high, drawer.rations.spreads [ static_cast < int32_t > ( item.shape ) ] );

	int32_t slot = modeling_find ( drawer, item.file );

	return slot < 0 ? RATIONS_WHOLE : rations_across ( eye, item.model, drawer.files [ slot ].low, drawer.files [ slot ].high, drawer.files [ slot ].spread );

}

void graphics::rations_view ( mesh_drawer& drawer, const ration_eye& eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };

	if ( rations_budget ( drawer ) <= 0 )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !items [ i ].material.empty ( ) )
			rations_raise ( drawer, items [ i ].material, rations_item ( drawer, eye, items [ i ] ) );

		for ( stock::name path : items [ i ].materials )
			rations_raise ( drawer, path, RATIONS_WHOLE );

	}

	if ( !standing )
		return;

	stock::list < float > most;

	most.resize ( standing->materials.count ( ) );

	for ( float& one : most )
		one = 0.0f;

	for ( const solid_block& block : standing->blocks ) {

		for ( int32_t i = 0; i < block.spots.count ( ); i++ ) {

			const solid_spot& spot = block.spots [ i ];

			if ( spot.material <= 0 || spot.material >= most.count ( ) || most [ spot.material ] >= RATIONS_WHOLE )
				continue;

			float model [ 16 ] = { };

			for ( int32_t c = 0; c < 3; c++ ) {

				stock::bytes_copy ( model + c * 4, block.looks [ i ].turn + c * 3, 12 );
				model [ 12 + c ] = static_cast < float > ( spot.place [ c ] - origin [ c ] );

			}

			most [ spot.material ] = stock::max ( most [ spot.material ], rations_across ( eye, model, low, high, drawer.rations.spreads [ static_cast < int32_t > ( spot.shape ) ] ) );

		}

	}

	for ( int32_t m = 1; m < most.count ( ); m++ )
		rations_raise ( drawer, standing->materials [ m ], most [ m ] );

}

bool graphics::rations_plain ( const material_slot& look ) {

	return look.paint < 0 && look.shift < 0 && !look.finish.wanted && look.look.cutout <= 0.0f && !look.failed;

}

void graphics::rations_end ( mesh_drawer& drawer ) {

	ration_state& state = drawer.rations;

	state.again = 0;
	state.asking = RATIONS_WHOLE;
	state.blur = 0.0f;
	rations_squeeze ( drawer );

	if ( rations_budget ( drawer ) <= 0 ) {

		for ( mesh_picture_slot& one : drawer.picture_files )
			one.ration.given = 0;

		return;

	}

	for ( mesh_picture_slot& one : drawer.picture_files )
		one.ration.across = one.fixed ? RATIONS_WHOLE : 0.0f;

	for ( const material_slot& look : drawer.looks ) {

		float least = stock::min ( stock::abs ( look.look.tiling [ 0 ] ), stock::abs ( look.look.tiling [ 1 ] ) );
		float across = !rations_plain ( look ) || least <= 0.0001f || look.across >= RATIONS_WHOLE ? RATIONS_WHOLE : look.across / least * RATIONS_SPARE;

		for ( int32_t p = 0; p < MATERIAL_COVER; p++ )
			for ( mesh_picture_slot& one : drawer.picture_files )
				if ( !look.pictures [ p ].empty ( ) && one.path == look.pictures [ p ] && one.shown == materials_shows ( p ) )
					one.ration.across = stock::max ( one.ration.across, across );

	}

	stock::list < ration_ask > asks;

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		one.ration.least = stock::max ( drawer.fewer [ static_cast < int32_t > ( one.group ) ], one.ration.tight );
		one.ration.had = one.uploaded ? one.fewer : -1;
		one.ration.used = one.used;

		if ( one.uploaded && one.ration.levels > 0 )
			asks.push ( one.ration );

	}

	ration_total total = rations_share ( asks.data ( ), asks.count ( ), static_cast < int64_t > ( rations_budget ( drawer ) ) * RATIONS_MEGABYTE );
	int32_t next = 0;

	state.blur = total.blur;

	for ( mesh_picture_slot& one : drawer.picture_files )
		if ( one.uploaded && one.ration.levels > 0 )
			one.ration.given = asks [ next++ ].given;

	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::PICTURES ) ] = total.whole;
	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::PICTURES_LEFT ) ] = total.whole - total.bytes;

}

int32_t graphics::rations_wanted ( const mesh_drawer& drawer, const mesh_picture_slot& of ) {

	return stock::max ( stock::max ( drawer.fewer [ static_cast < int32_t > ( of.group ) ], of.ration.tight ), of.ration.given );

}

bool graphics::rations_settled ( mesh_drawer& drawer, const mesh_picture_slot& of ) {

	if ( of.made != of.how )
		return false;

	if ( of.fewer == rations_wanted ( drawer, of ) || ( !drawer.patient && drawer.rations.again >= RATIONS_A_FRAME ) )
		return true;

	drawer.rations.again++;

	return false;

}