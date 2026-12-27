#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "play/handing/handing.h"
#include "play/airing/airing.h"
#include "play/charting/charting.h"
#include "play/heavens/heavens.h"
#include "play/trailing/trailing.h"
#include "play/paneling/paneling.h"
#include "play/plotting/plotting.h"
#include "play/cording/cording.h"
#include "play/valuing/valuing.h"
#include "play/watering/watering.h"
#include "play/quality/quality.h"
#include "play/zones/zones.h"
#include "play/decals/decals.h"
#include "play/sketch_looks/sketch_looks.h"
#include "play/splats/splats.h"
#include "play/filtering/filtering.h"
#include "play/livening/livening.h"
#include "play/flaring/flaring.h"
#include "play/hazing/hazing.h"
#include "play/clouding/clouding.h"
#include "play/coating/coating.h"
#include "play/surrounding/surrounding.h"
#include "play/silvering/silvering.h"
#include "graphics/focusing/focusing.h"
#include "graphics/lensing/lensing.h"
#include "play/cels/playing/playing.h"
#include "play/photometry/photometry.h"
#include "world/cells/cells.h"
#include "gpu/formats/formats.h"
#include "play/finishing/finishing.h"
#include "play/marking/marking.h"
#include "play/singling/singling.h"
#include "play/sloshing/sloshing.h"
#include "play/solids/solids.h"
#include "play/rowing/rowing.h"
#include "play/still_models/still_models.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "play/morphs/morphs.h"
#include "play/stepping/stepping.h"
#include "play/glowing/glowing.h"
#include "play/graining/graining.h"
#include "play/lineup/lineup.h"
#include "play/pixeling/pixeling.h"
#include "play/break_looks/break_looks.h"
#include "play/carve_looks/carve_looks.h"
#include "play/ground_looks/ground_looks.h"
#include "play/drape_looks/drape_looks.h"
#include "play/pour_looks/pour_looks.h"
#include "play/rope_looks/rope_looks.h"
#include "play/ribbons/ribbons.h"
#include "play/stretching/stretching.h"
#include "play/tiling/tiling.h"
#include "play/shadowing/shadowing.h"
#include "play/camerawork/gathering/gathering.h"
#include "play/camerawork/pursuing/pursuing.h"
#include "play/camerawork/kicking/kicking.h"
#include "play/camerawork/shaking/shaking.h"
#include "play/camerawork/shots/shots.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/flats/flats.h"
#include "animation/skins/skins.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "world/resources/resources.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "world/lines/lines.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/containers/lookup/lookup.h"

void play::drawing_add ( world::schedule& plan, code::module_output* output ) {

	if ( world::schedule_find ( plan, DRAWING_SYSTEM ) >= 0 )
		return;

	animating_add ( plan );

	world::system_record meshes;

	meshes.name = stock::text ( DRAWING_MESHES_SYSTEM );
	meshes.when = world::phase::DRAW;
	meshes.run = drawing_meshes;
	meshes.given = output;
	meshes.module = -1;
	world::schedule_add ( plan, meshes );

	world::system_record made;

	made.name = stock::text ( DRAWING_SYSTEM );
	made.when = world::phase::DRAW;
	made.run = drawing_shapes;
	made.given = output;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::drawing_shapes ( world::system_context& context ) {

	world::world& in = *context.in;
	const code::module_output* output = static_cast < const code::module_output* > ( context.record->given );
	const uint8_t* seen = world::resource_read ( in, in.types.view );

	if ( !output || !seen || ( !output->shape && !output->picture ) )
		return;

	lathe::view facts;

	stock::bytes_copy ( &facts, seen, sizeof ( lathe::view ) );

	if ( facts.width <= 0 || facts.height <= 0 )
		return;

	lineup_shelf once;
	lineup_shelf& shelf = output->lineup ? *static_cast < lineup_shelf* > ( output->lineup ) : once;
	float width = static_cast < float > ( facts.width );
	float height = static_cast < float > ( facts.height );
	drawing_seat seats [ DRAWING_EYES_MOST ];
	int32_t count = drawing_seats ( in, in.types.camera_2d, seats );
	int32_t first = count > 0 && seats [ 0 ].whole ? 1 : 0;

	if ( count == 0 || first == 1 )
		drawing_flat_view ( in, *output, drawing_find_camera ( in, width, height ), width, height, shelf.whole, shelf.stencils_most );

	shelf.parts.resize ( count - first );

	for ( int32_t i = first; i < count && output->clip && output->push; i++ ) {

		lathe::camera_2d lens;
		drawing_box box;

		if ( !world::cells_read ( in, seats [ i ].one, in.types.camera_2d, lens ) || !drawing_part ( lens.view, width, height, box ) )
			continue;

		const float corner [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, box.left, box.top };

		output->clip ( output->given, box.left, box.top, box.width, box.height );
		output->push ( output->given, corner );
		drawing_flat_view ( in, *output, drawing_camera_read ( in, seats [ i ].one, box.width, box.height ), box.width, box.height, shelf.parts [ i - first ], shelf.stencils_most );
		output->pop ( output->given );
		output->unclip ( output->given );

	}

	drawing_tell_stencils ( context, *output, shelf );

}

void play::drawing_flat_view ( world::world& in, const code::module_output& output, const drawing_camera& camera, float width, float height, lineup_state& kept, int32_t stencils_most ) {

	drawing_frame frame = drawing_frame_of ( camera, width, height );

	lineup_update ( kept, in, frame );

	if ( output.shape && camera.background [ 3 ] > 0.0f ) {

		lathe::shape sky;

		sky.center [ 0 ] = width * 0.5f;
		sky.center [ 1 ] = height * 0.5f;
		sky.size [ 0 ] = width;
		sky.size [ 1 ] = height;

		for ( int32_t c = 0; c < 4; c++ )
			sky.color [ c ] = camera.background [ c ];

		output.shape ( output.given, sky );

	}

	float affine [ 6 ] = { };
	bool sheaves = output.sheaf && !( kept.normals && drawing_lit_2d ( in ) );

	lineup_follows ( kept.frame, frame, affine );

	kept.shared.clear ( );

	if ( kept.coats )
		drawing_shared_gather ( in, kept.shared );

	drawing_stencils ( in, output, frame, kept, stencils_most );

	bool coarse = drawing_coarse ( output, frame );

	for ( const lineup_span& span : kept.spans ) {

		if ( output.cut )
			output.cut ( output.given, span.stencil >= 0 ? kept.stencil_places [ span.stencil ] : -1, span.outside, span.stencil >= 0 ? stenciling_edge ( in, kept.stencils [ span.stencil ] ) : 0.0f );

		drawing_coat ( in, output, frame, kept, span.coated );

		if ( span.way == lineup_way::SPRITES && sheaves && span.coated < 0 ) {

			output.sheaf ( output.given, lineup_sheaf ( kept ), affine, kept.runs.data ( ) + span.first, span.count );

			continue;

		}

		if ( span.way == lineup_way::SPRITES ) {

			for ( int32_t i = span.first; i < span.first + span.count; i++ )
				drawing_pictures ( in, output, kept, frame, kept.runs [ i ].first, kept.runs [ i ].count );

			continue;

		}

		for ( int32_t i = span.first; i < span.first + span.count; i++ )
			drawing_flat_item ( in, output, frame, kept, i );

	}

	if ( output.cut )
		output.cut ( output.given, -1, false, 0.0f );

	drawing_coat ( in, output, frame, kept, -1 );

	stock::list < lathe::shape > ropes;
	graphics::flat_lighting lighting;

	rope_looks_flat ( in, frame, ropes );

	for ( int32_t i = 0; output.shape && i < ropes.count ( ); i++ )
		output.shape ( output.given, ropes [ i ] );

	if ( coarse )
		output.coarse_close ( output.given );

	if ( output.lights && drawing_lights_2d ( in, frame, kept, lighting ) )
		output.lights ( output.given, lighting, width, height );

}

bool play::drawing_coarse ( const code::module_output& output, const drawing_frame& frame ) {

	float grid [ 2 ] = { };

	if ( !( frame.step > 1.0f ) || !output.coarse_open || !output.coarse_close )
		return false;

	drawing_grid ( frame, grid );

	int32_t across = static_cast < int32_t > ( stock::ceil ( frame.width / frame.step ) ) + 1;
	int32_t down = static_cast < int32_t > ( stock::ceil ( frame.height / frame.step ) ) + 1;

	return output.coarse_open ( output.given, grid [ 0 ] - frame.step, grid [ 1 ] - frame.step, frame.step, across, down );

}

void play::drawing_tell_stencils ( const world::system_context& context, const code::module_output& output, lineup_shelf& shelf ) {

	stock::list < world::entity > over;

	for ( int32_t i = -1; i < shelf.parts.count ( ); i++ ) {

		const lineup_state& state = i < 0 ? shelf.whole : shelf.parts [ i ];

		for ( int32_t k = shelf.stencils_most; k < state.stencils.count ( ); k++ )
			if ( over.find ( state.stencils [ k ] ) < 0 )
				over.push ( state.stencils [ k ] );

	}

	for ( world::entity one : over ) {

		if ( !output.report || shelf.told.find ( one ) >= 0 )
			continue;

		lathe::entity which;
		code::module_report made;

		stock::bytes_copy ( &which, &one, sizeof ( which ) );

		const lathe::report_value given [ 2 ] = { which, shelf.stencils_most };

		made.level = lathe::report_level::WARNING;
		made.words = "the stencil {} cuts nothing: a view draws at most {} stencils, the stencils setting of the project";
		made.given = given;
		made.count = 2;
		made.system = DRAWING_SYSTEM;
		made.from = &context;
		output.report ( output.teller, made );

	}

	shelf.told = over;

}

void play::drawing_stencils ( world::world& in, const code::module_output& output, const drawing_frame& frame, lineup_state& kept, int32_t most ) {

	kept.stencil_places.clear ( );

	for ( int32_t k = 0; k < kept.stencils.count ( ); k++ ) {

		world::entity one = kept.stencils [ k ];
		stenciling_by by = stenciling_of ( in, one );
		int32_t under = by.stencil.valid ( ) ? kept.stencils.find ( by.stencil ) : -1;
		int32_t place = -1;

		if ( output.cut )
			output.cut ( output.given, under >= 0 && under < k ? kept.stencil_places [ under ] : -1, by.outside, under >= 0 ? stenciling_edge ( in, by.stencil ) : 0.0f );

		if ( k < most && output.stencil_open && output.stencil_close && output.stencil_open ( output.given ) ) {

			for ( int32_t i : kept.stencil_items ) {

				if ( !( kept.items [ i ].drawn.one == one ) )
					continue;

				drawing_coat ( in, output, frame, kept, kept.items [ i ].coated ? i : -1 );
				drawing_flat_item ( in, output, frame, kept, i );

			}

			place = output.stencil_close ( output.given );

		}

		kept.stencil_places.push ( place );

	}

}

bool play::drawing_coat_of ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, graphics::coat_wish& out ) {

	lathe::material_2d from;
	world::store_handle file;

	if ( !world::cells_read ( in, one, in.types.material_2d, from ) || !( frame.scale > 0.0f ) )
		return false;

	stock::bytes_copy ( &file, &from.file, sizeof ( file ) );
	stock::bytes_copy ( out.own, &from.own, sizeof ( out.own ) );
	out.path = world::store_text ( in.data, file );
	out.scale = frame.scale;
	out.across [ 0 ] = static_cast < float > ( frame.x - static_cast < double > ( ( frame.left + frame.width * 0.5f ) / frame.scale ) );
	out.across [ 1 ] = static_cast < float > ( frame.y + static_cast < double > ( ( frame.top + frame.height * 0.5f ) / frame.scale ) );
	out.depth = static_cast < float > ( placed.position.z );
	out.time = static_cast < float > ( drawing_seconds ( in, 0.0 ) );

	return out.path && out.path [ 0 ];

}

void play::drawing_coat ( const world::world& in, const code::module_output& output, const drawing_frame& frame, const lineup_state& kept, int32_t i ) {

	if ( !output.coat )
		return;

	if ( i < 0 ) {

		output.coat ( output.given, nullptr );

		return;

	}

	graphics::coat_wish wish;

	wish.shared = kept.shared.data ( );
	wish.shared_count = kept.shared.count ( );
	output.coat ( output.given, drawing_coat_of ( in, kept.items [ i ].drawn.one, kept.items [ i ].drawn.placed, frame, wish ) ? &wish : nullptr );

}

void play::drawing_flat_item ( world::world& in, const code::module_output& output, const drawing_frame& frame, lineup_state& kept, int32_t i ) {

	const drawing_item& item = kept.items [ i ].drawn;
	code::module_mesh bent;
	drawing_frame slid = frame;

	slid.x -= item.slid [ 0 ];
	slid.y -= item.slid [ 1 ];

	switch ( lineup_way_of ( kept.items [ i ] ) ) {

		case lineup_way::SHAPES:

			if ( output.shape )
				output.shape ( output.given, drawing_shape ( in, item, frame ) );

			break;

		case lineup_way::TILES:

			kept.cells.clear ( );
			tiling_pictures ( in, item.one, item.placed, frame, kept.cells );

			for ( int32_t c = 0; output.picture && c < kept.cells.count ( ); c++ )
				output.picture ( output.given, kept.cells [ c ] );

			break;

		case lineup_way::STRETCHED:

			kept.cells.clear ( );
			stretching_pictures ( in, item, frame, kept.cells );

			for ( int32_t c = 0; output.picture && c < kept.cells.count ( ); c++ )
				output.picture ( output.given, kept.cells [ c ] );

			break;

		case lineup_way::RIBBONS: {

			ribbon_mesh fill;
			ribbon_mesh edge;

			if ( !output.mesh || !ribbons_meshes ( in, item, frame, fill, edge ) )
				break;

			if ( fill.shown.count >= 3 )
				output.mesh ( output.given, fill.shown );

			if ( edge.shown.count >= 3 )
				output.mesh ( output.given, edge.shown );

			break;

		}

		case lineup_way::GRAINS: {

			code::module_picture field;

			if ( output.picture && graining_picture ( in, item.one, item.placed, frame, field ) )
				output.picture ( output.given, field );

			break;

		}

		default:

			if ( output.mesh && drawing_skin ( in, item.one, slid, kept.bent_points, kept.bent_corners, bent ) )
				output.mesh ( output.given, bent );
			else
				drawing_pictures ( in, output, kept, frame, i, 1 );

			break;

	}

}

void play::drawing_pictures ( const world::world& in, const code::module_output& output, const lineup_state& kept, const drawing_frame& frame, int32_t first, int32_t count ) {

	for ( int32_t i = first; output.picture && i < first + count; i++ ) {

		code::module_picture one;

		if ( drawing_picture ( in, kept.items [ i ].drawn, frame, one ) )
			output.picture ( output.given, one );

	}

}

bool play::drawing_lit_2d ( world::world& in ) {

	world::query_walk walk;
	world::query_chunk chunk;

	return world::query_each ( in, in.types.light_2d, walk, chunk );

}

void play::drawing_point ( const drawing_frame& frame, double x, double y, stock::list < float >& out ) {

	out.push ( frame.left + frame.width * 0.5f + static_cast < float > ( ( x - frame.x ) * frame.scale ) );
	out.push ( frame.top + frame.height * 0.5f - static_cast < float > ( ( y - frame.y ) * frame.scale ) );

}

bool play::drawing_lights_2d ( world::world& in, const drawing_frame& frame, lineup_state& kept, graphics::flat_lighting& out ) {

	kept.lamps.clear ( );

	world::query_walk walk;
	world::query_chunk chunk;
	bool any = glowing_flood ( in, frame, out.flood );
	bool shadowed = out.flood.strength > 0.0f;

	while ( world::query_each ( in, in.types.light_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::light_2d lamp;

			stock::bytes_copy ( &lamp, world::world_read ( in, chunk.ids [ r ], in.types.light_2d ), sizeof ( lamp ) );
			any = true;

			if ( lamp.kind == lathe::LIGHT_2D_GLOBAL ) {

				out.ambient [ 0 ] += lamp.color.x * lamp.intensity;
				out.ambient [ 1 ] += lamp.color.y * lamp.intensity;
				out.ambient [ 2 ] += lamp.color.z * lamp.intensity;

				continue;

			}

			kept.lamps.push ( drawing_light_2d ( in, chunk.ids [ r ], frame, lamp ) );
			shadowed = shadowed || lamp.shadows;

		}

	}

	if ( !any )
		return false;

	shadowing_reach reach;

	if ( shadowed )
		shadowing_outlines ( in, frame, kept.outline, kept.casters, out.flood.strength <= 0.0f && shadowing_reached ( kept.lamps, frame, reach ) ? &reach : nullptr );

	glowing_gather ( in, frame, kept );
	out.lights = kept.lamps.data ( );
	out.light_count = kept.lamps.count ( );
	out.glows = kept.glows.data ( );
	out.glow_count = kept.glows.count ( );
	out.points = kept.outline.data ( );
	out.casters = kept.casters.data ( );
	out.caster_count = shadowed ? kept.casters.count ( ) : 0;

	return true;

}

graphics::flat_light play::drawing_light_2d ( const world::world& in, world::entity one, const drawing_frame& frame, const lathe::light_2d& lamp ) {

	world::placed_transform placed = drawing_place ( in, one );
	graphics::flat_light made;
	world::store_handle picture;
	float grow = stock::max ( stock::abs ( placed.scale.x ), stock::abs ( placed.scale.y ) ) * frame.scale;
	float turn = drawing_turn ( placed.rotation );
	float outer = stock::clamp ( lamp.cone, 1.0f, 360.0f );
	float inner = stock::clamp ( lamp.inner, 0.0f, outer - 1.0f );

	switch ( lamp.kind ) {

		case lathe::LIGHT_2D_SPOT: made.kind = graphics::flat_light_kind::SPOT; break;
		case lathe::LIGHT_2D_AREA: made.kind = graphics::flat_light_kind::AREA; break;
		case lathe::LIGHT_2D_SUN: made.kind = graphics::flat_light_kind::SUN; break;
		default: break;

	}

	made.center [ 0 ] = frame.left + frame.width * 0.5f + static_cast < float > ( ( placed.position.x - frame.x ) * frame.scale );
	made.center [ 1 ] = frame.top + frame.height * 0.5f - static_cast < float > ( ( placed.position.y - frame.y ) * frame.scale );
	made.direction [ 0 ] = stock::cos ( turn );
	made.direction [ 1 ] = -stock::sin ( turn );
	made.radius = lamp.radius * grow;
	made.height = stock::max ( lamp.height, 0.0f ) * grow;
	made.soft = stock::max ( lamp.soft, 0.0f ) * grow;
	made.outer = stock::cos ( outer * stock::pi_float / 360.0f );
	made.inner = stock::cos ( inner * stock::pi_float / 360.0f );
	made.shadows = lamp.shadows;
	made.color [ 0 ] = lamp.color.x * lamp.intensity;
	made.color [ 1 ] = lamp.color.y * lamp.intensity;
	made.color [ 2 ] = lamp.color.z * lamp.intensity;
	stock::bytes_copy ( &picture, &lamp.picture, 8 );

	if ( made.kind == graphics::flat_light_kind::AREA ) {

		made.half [ 0 ] = stock::abs ( lamp.size.x ) * 0.5f * grow;
		made.half [ 1 ] = stock::abs ( lamp.size.y ) * 0.5f * grow;

	}

	if ( made.kind != graphics::flat_light_kind::SUN )
		made.picture = world::store_text ( in.data, picture );

	made.code = world::cells_text ( in, lamp.code );

	if ( made.code && made.code [ 0 ] && frame.scale > 0.0f ) {

		stock::bytes_copy ( made.own, &lamp.own, sizeof ( made.own ) );
		made.time = static_cast < float > ( drawing_seconds ( in, 0.0 ) );
		made.unit = 1.0f / frame.scale;
		made.across [ 0 ] = static_cast < float > ( frame.x - static_cast < double > ( ( frame.left + frame.width * 0.5f ) / frame.scale ) );
		made.across [ 1 ] = static_cast < float > ( frame.y + static_cast < double > ( ( frame.top + frame.height * 0.5f ) / frame.scale ) );

	}

	return made;

}

int32_t play::drawing_rank ( const drawing_item& item ) {

	return item.tiles ? LINEUP_TILES : item.sprite ? LINEUP_SPRITE : item.grains ? LINEUP_GRAINS : item.ribbon ? LINEUP_RIBBON : 0;

}

play::drawing_frame play::drawing_frame_of ( const drawing_camera& camera, float width, float height ) {

	drawing_frame made;

	made.x = camera.x;
	made.y = camera.y;
	made.scale = camera.height > 0.0f ? height / camera.height : 1.0f;
	made.width = width;
	made.height = height;
	made.sees = camera.sees;

	if ( camera.pixels > 0.0f && camera.height > 0.0f ) {

		float zoom = stock::max ( 1.0f, stock::round ( height / ( camera.height * camera.pixels ) ) );

		made.scale = zoom * camera.pixels;
		made.x = stock::round ( camera.x * made.scale ) / made.scale;
		made.y = stock::round ( camera.y * made.scale ) / made.scale;
		made.snap = true;
		made.step = camera.coarse ? zoom : 1.0f;

	}

	return made;

}

void play::drawing_grid ( const drawing_frame& view, float* out ) {

	const float middle [ 2 ] = { view.left + view.width * 0.5f, view.top + view.height * 0.5f };
	const double moved [ 2 ] = { -view.x * view.scale, view.y * view.scale };

	for ( int32_t i = 0; i < 2; i++ ) {

		double at = stock::round ( middle [ i ] + moved [ i ] );

		out [ i ] = static_cast < float > ( at - stock::floor ( at / view.step ) * view.step );

	}

}

void play::drawing_snap ( const drawing_frame& view, float* center, const float* size ) {

	if ( !view.snap )
		return;

	float grid [ 2 ] = { };

	if ( view.step > 1.0f )
		drawing_grid ( view, grid );

	for ( int32_t i = 0; i < 2; i++ ) {

		float half = stock::round ( size [ i ] / view.step ) * view.step * 0.5f;

		center [ i ] = stock::round ( ( center [ i ] - half - grid [ i ] ) / view.step ) * view.step + grid [ i ] + half;

	}

}

bool play::drawing_picture ( const world::world& in, const drawing_item& item, const drawing_frame& view, code::module_picture& out ) {

	const uint8_t* cell = world::world_read ( in, item.one, in.types.sprite_2d );
	world::store_handle handle;
	float size [ 2 ] = { 1.0f, 1.0f };
	float pivot [ 2 ] = { 0.5f, 0.5f };
	uint32_t frame = 0;
	uint32_t columns = 1;
	uint32_t rows = 1;

	if ( !cell )
		return false;

	stock::bytes_copy ( &handle, cell, 8 );
	stock::bytes_copy ( out.color, cell + 8, 16 );
	stock::bytes_copy ( size, cell + 24, 8 );
	stock::bytes_copy ( pivot, cell + 32, 8 );
	stock::bytes_copy ( &frame, cell + 40, 4 );
	stock::bytes_copy ( &columns, cell + 44, 4 );
	stock::bytes_copy ( &rows, cell + 48, 4 );
	out.flip_x = cell [ 52 ] != 0;
	out.flip_y = cell [ 53 ] != 0;
	out.crisp = cell [ 54 ] == 0;
	out.path = world::store_text ( in.data, handle );

	if ( !out.path || !out.path [ 0 ] )
		return false;

	stock::bytes_copy ( &handle, cell + 56, 8 );
	out.normals = world::store_text ( in.data, handle );

	if ( out.normals && !out.normals [ 0 ] )
		out.normals = nullptr;

	columns = stock::clamp < uint32_t > ( columns, 1u, TYPES_SPRITE_SHEET_MOST );
	rows = stock::clamp < uint32_t > ( rows, 1u, TYPES_SPRITE_SHEET_MOST );
	frame %= columns * rows;
	out.window [ 0 ] = static_cast < float > ( frame % columns ) / static_cast < float > ( columns );
	out.window [ 1 ] = static_cast < float > ( frame / columns ) / static_cast < float > ( rows );
	out.window [ 2 ] = 1.0f / static_cast < float > ( columns );
	out.window [ 3 ] = 1.0f / static_cast < float > ( rows );
	cel_window ( in, item.one, out.window );
	drawing_lay ( item, view, size, pivot, out );

	return true;

}

void play::drawing_lay ( const drawing_item& item, const drawing_frame& view, const float* size, const float* pivot, code::module_picture& out ) {

	out.size [ 0 ] = stock::abs ( item.placed.scale.x * size [ 0 ] ) * view.scale;
	out.size [ 1 ] = stock::abs ( item.placed.scale.y * size [ 1 ] ) * view.scale;
	out.angle = -drawing_turn ( item.placed.rotation );
	drawing_middle ( view, item.placed.position, out.size, pivot, out.angle, out.center );

}

void play::drawing_middle ( const drawing_frame& view, const stock::vector3d& position, const float* size, const float* pivot, float angle, float* out ) {

	float shift_x = ( 0.5f - pivot [ 0 ] ) * size [ 0 ];
	float shift_y = ( pivot [ 1 ] - 0.5f ) * size [ 1 ];
	float c = angle == 0.0f ? 1.0f : stock::cos ( angle );
	float s = angle == 0.0f ? 0.0f : stock::sin ( angle );

	out [ 0 ] = view.left + view.width * 0.5f + static_cast < float > ( position.x - view.x ) * view.scale + shift_x * c - shift_y * s;
	out [ 1 ] = view.top + view.height * 0.5f - static_cast < float > ( position.y - view.y ) * view.scale + shift_x * s + shift_y * c;

	if ( angle == 0.0f )
		drawing_snap ( view, out, size );

}

bool play::drawing_skin ( const world::world& in, world::entity one, const drawing_frame& view, stock::list < float >& points, stock::list < float >& corners, code::module_mesh& out ) {

	const uint8_t* cell = in.types.sprite_2d >= 0 ? world::world_read ( in, one, in.types.sprite_2d ) : nullptr;
	animation::skin_mesh mesh;
	world::store_handle handle;
	uint32_t frame = 0;
	uint32_t columns = 1;
	uint32_t rows = 1;

	points.clear ( );
	corners.clear ( );

	if ( !cell || !animation::skins_is ( in, one ) || !animation::skins_mesh ( in, one, mesh ) )
		return false;

	stock::bytes_copy ( &handle, cell, 8 );
	stock::bytes_copy ( out.color, cell + 8, 16 );
	stock::bytes_copy ( &frame, cell + 40, 4 );
	stock::bytes_copy ( &columns, cell + 44, 4 );
	stock::bytes_copy ( &rows, cell + 48, 4 );
	out.path = world::store_text ( in.data, handle );
	out.crisp = cell [ 54 ] == 0;

	if ( !out.path || !out.path [ 0 ] )
		return false;

	bool flip_x = cell [ 52 ] != 0;
	bool flip_y = cell [ 53 ] != 0;

	columns = stock::clamp < uint32_t > ( columns, 1u, TYPES_SPRITE_SHEET_MOST );
	rows = stock::clamp < uint32_t > ( rows, 1u, TYPES_SPRITE_SHEET_MOST );
	frame %= columns * rows;

	float window [ 4 ] = { static_cast < float > ( frame % columns ) / static_cast < float > ( columns ), static_cast < float > ( frame / columns ) / static_cast < float > ( rows ), 1.0f / static_cast < float > ( columns ), 1.0f / static_cast < float > ( rows ) };

	cel_window ( in, one, window );

	for ( int32_t corner : mesh.triangles ) {

		float u = mesh.corners [ corner * 2 ];
		float v = mesh.corners [ corner * 2 + 1 ];

		u = flip_x ? 1.0f - u : u;
		v = flip_y ? 1.0f - v : v;
		points.push ( view.left + view.width * 0.5f + static_cast < float > ( ( mesh.points [ corner * 2 ] - view.x ) * view.scale ) );
		points.push ( view.top + view.height * 0.5f - static_cast < float > ( ( mesh.points [ corner * 2 + 1 ] - view.y ) * view.scale ) );
		corners.push ( window [ 0 ] + u * window [ 2 ] );
		corners.push ( window [ 1 ] + ( 1.0f - v ) * window [ 3 ] );

	}

	out.points = points.data ( );
	out.corners = corners.data ( );
	out.count = mesh.triangles.count ( );

	return out.count >= 3;

}

world::placed_transform play::drawing_place ( const world::world& in, world::entity one ) {

	return in.smooth ? world::smoothing_place ( in, one ) : world::transforms_world ( in, one );

}

play::drawing_camera play::drawing_find_camera ( world::world& in, float width, float height ) {

	shot_seen seen = shots_seen ( in, in.types.camera_2d );

	if ( !seen.live.valid ( ) )
		return drawing_camera ( );

	drawing_camera found = drawing_camera_read ( in, seen.live, width, height );

	if ( seen.gone >= 1.0f )
		return found;

	const drawing_camera live = found;
	float tall = stock::log ( live.height );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.camera_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			float share = chunk.ids [ r ] == seen.live ? 0.0f : shots_share ( in, seen, chunk.ids [ r ] );

			if ( share <= 0.0f )
				continue;

			drawing_camera other = drawing_camera_read ( in, chunk.ids [ r ], width, height );

			found.x += ( other.x - live.x ) * share;
			found.y += ( other.y - live.y ) * share;
			tall += ( stock::log ( other.height ) - stock::log ( live.height ) ) * share;

			for ( int32_t i = 0; i < 4; i++ )
				found.background [ i ] += ( other.background [ i ] - live.background [ i ] ) * share;

		}

	}

	found.height = stock::exp ( tall );

	return found;

}

play::drawing_camera play::drawing_camera_read ( const world::world& in, world::entity one, float width, float height ) {

	drawing_camera made;
	world::placed_transform placed = drawing_place ( in, one );
	const uint8_t* cell = world::world_read ( in, one, in.types.camera_2d );
	float tall = 0.0f;

	stock::bytes_copy ( &tall, cell, 4 );
	stock::bytes_copy ( made.background, cell + 4, 16 );
	stock::bytes_copy ( &made.pixels, cell + 20, 4 );
	made.coarse = cell [ 40 ] != 0;
	made.height = gathering_height ( in, one, tall > 0.0f ? tall : DRAWING_HEIGHT, height > 0.0f ? width / height : 0.0f );
	made.sees = framing_sees ( in, one );

	float scale = drawing_frame_of ( made, width, height ).scale;

	pursuing_frame ( in, one, width * 0.5 / scale, height * 0.5 / scale, placed.position.x, placed.position.y );
	shaking_frame ( in, one, placed.position, placed.rotation );
	kicking_frame ( in, one, placed.position, placed.rotation );
	made.x = placed.position.x;
	made.y = placed.position.y;

	return made;

}

play::drawing_item play::drawing_item_of ( const world::world& in, world::entity one ) {

	drawing_item made;

	made.one = one;
	made.placed = drawing_place ( in, one );
	made.key = world::scene_key ( in, one );
	made.depth = depths_of ( in, one, made.placed, made.key );

	return made;

}

float play::drawing_turn ( const stock::quaternion& rotation ) {

	return 2.0f * stock::atan2 ( rotation.z, rotation.w );

}

lathe::shape play::drawing_shape ( const world::world& in, const drawing_item& item, const drawing_frame& view ) {

	lathe::shape made;
	const uint8_t* cell = world::world_read ( in, item.one, in.types.shape_2d );
	uint32_t kind = 0;
	float scale = view.scale;

	if ( cell ) {

		stock::bytes_copy ( &kind, cell, 4 );
		stock::bytes_copy ( made.color, cell + 4, 16 );

	}

	made.kind = kind == lathe::SHAPE_2D_CIRCLE ? lathe::shape_kind::ELLIPSE : lathe::shape_kind::BOX;
	made.center [ 0 ] = view.left + view.width * 0.5f + static_cast < float > ( item.placed.position.x - view.x ) * scale;
	made.center [ 1 ] = view.top + view.height * 0.5f - static_cast < float > ( item.placed.position.y - view.y ) * scale;
	made.size [ 0 ] = stock::abs ( item.placed.scale.x ) * scale;
	made.size [ 1 ] = stock::abs ( item.placed.scale.y ) * scale;
	made.angle = -drawing_turn ( item.placed.rotation );

	if ( made.angle == 0.0f )
		drawing_snap ( view, made.center, made.size );

	return made;

}

void play::drawing_meshes ( world::system_context& context ) {

	world::world& in = *context.in;
	const code::module_output* output = static_cast < const code::module_output* > ( context.record->given );
	const uint8_t* seen = world::resource_read ( in, in.types.view );

	if ( !output || !output->scene || !output->kept || !seen || in.types.mesh_3d < 0 )
		return;

	lathe::view facts;
	drawing_seat seats [ DRAWING_EYES_MOST ];

	stock::bytes_copy ( &facts, seen, sizeof ( lathe::view ) );

	if ( facts.width <= 0 || facts.height <= 0 )
		return;

	graphics::scene_keep& kept = *output->kept;
	float width = static_cast < float > ( facts.width );
	float height = static_cast < float > ( facts.height );
	int32_t count = drawing_seats ( in, in.types.camera_3d, seats );
	lathe::quality_3d quality = quality_find ( in );
	sketch_part sketched = output->sketcher ? sketch_looks_part ( in, false ) : sketch_part::EVERY;

	if ( count > 0 ) {

		solids_gather ( in, kept.standing );
		drawing_into_pictures ( in, facts.time, kept );

		for ( const graphics::scene_view& one : kept.pictures )
			output->scene ( output->given, one, 0.0f, 0.0f, 0.0f, 0.0f );

	}

	while ( kept.others.count ( ) < count - 1 )
		kept.others.push ( graphics::scene_view ( ) );

	for ( int32_t i = 0; i < count; i++ ) {

		drawing_eye eye;

		if ( seats [ i ].whole )
			drawing_find_eye ( in, eye );
		else
			drawing_eye_read ( in, seats [ i ], eye );

		quality_eye ( quality, eye );

		drawing_box box;

		if ( !drawing_part ( { eye.part [ 0 ], eye.part [ 1 ], eye.part [ 2 ], eye.part [ 3 ] }, width, height, box ) )
			continue;

		graphics::scene_view& view = i == 0 ? kept.view : kept.others [ i - 1 ];

		drawing_view_fill ( in, eye, box.width / box.height, kept, view );
		quality_light ( quality, view.light );
		view.time = facts.time;

		if ( output->sketcher )
			sketch_looks_solid ( *static_cast < const sketches_state* > ( output->sketcher ), sketched, eye.place, view );

		output->scene ( output->given, view, box.left, box.top, box.width, box.height );

	}

}

void play::drawing_into_pictures ( world::world& in, double time, graphics::scene_keep& kept ) {

	world::query_walk walk;
	world::query_chunk chunk;
	lathe::quality_3d quality = quality_find ( in );
	int32_t count = 0;

	while ( world::query_each ( in, in.types.camera_picture, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && count < DRAWING_PICTURES_MOST; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::camera_picture picture;
			drawing_eye eye;

			world::cells_read ( in, one, in.types.camera_picture, picture );

			stock::name name ( world::cells_text ( in, picture.name ) );

			if ( name.empty ( ) || !world::world_has ( in, one, in.types.camera_3d ) || !world::world_shown ( in, one ) )
				continue;

			if ( kept.pictures.count ( ) == count )
				kept.pictures.push ( graphics::scene_view ( ) );

			graphics::scene_view& view = kept.pictures [ count++ ];

			view.into_size [ 0 ] = stock::clamp ( picture.width, LIVING_SIDE_LEAST, LIVING_SIDE_MOST );
			view.into_size [ 1 ] = stock::clamp ( picture.height, LIVING_SIDE_LEAST, LIVING_SIDE_MOST );
			drawing_eye_read ( in, { one, world::scene_key ( in, one ) }, eye );
			quality_eye ( quality, eye );
			drawing_view_fill ( in, eye, static_cast < float > ( view.into_size [ 0 ] ) / static_cast < float > ( view.into_size [ 1 ] ), kept, view );
			quality_light ( quality, view.light );
			view.time = time;
			view.into = name;

		}

	}

	kept.pictures.cut ( count );

}

bool play::drawing_whole ( const lathe::vector4& view ) {

	return view.x <= 0.0f && view.y <= 0.0f && view.x + view.z >= 1.0f && view.y + view.w >= 1.0f;

}

bool play::drawing_part ( const lathe::vector4& view, float width, float height, drawing_box& out ) {

	out.left = stock::round ( stock::saturate ( view.x ) * width );
	out.top = stock::round ( stock::saturate ( view.y ) * height );
	out.width = stock::round ( stock::saturate ( view.x + view.z ) * width ) - out.left;
	out.height = stock::round ( stock::saturate ( view.y + view.w ) * height ) - out.top;

	return out.width >= 1.0f && out.height >= 1.0f;

}

int32_t play::drawing_seats ( world::world& in, int32_t cameras, drawing_seat* out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	world::entity behind = shots_best ( in, cameras );
	int32_t count = 1;
	bool any = shots_whole ( in, behind, cameras );

	while ( world::query_each ( in, cameras, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			drawing_seat one { chunk.ids [ r ], world::scene_key ( in, chunk.ids [ r ] ) };

			if ( ( cameras == in.types.camera_3d && world::world_has ( in, one.one, in.types.camera_picture ) ) || shots_whole ( in, one.one, cameras ) )
				continue;

			if ( count == DRAWING_EYES_MOST && one.key > out [ count - 1 ].key )
				continue;

			int32_t at = count == DRAWING_EYES_MOST ? count - 1 : count++;

			for ( ; at > 1 && out [ at - 1 ].key > one.key; at-- )
				out [ at ] = out [ at - 1 ];

			out [ at ] = one;

		}

	}

	if ( any )
		out [ 0 ] = { behind, world::scene_key ( in, behind ), true };

	for ( int32_t i = 1; !any && i < count; i++ )
		out [ i - 1 ] = out [ i ];

	return any ? count : count - 1;

}

bool play::drawing_find_eye ( world::world& in, drawing_eye& out ) {

	shot_seen seen = shots_seen ( in, in.types.camera_3d );

	if ( !seen.live.valid ( ) )
		return false;

	drawing_eye_read ( in, { seen.live, world::scene_key ( in, seen.live ) }, out );

	if ( seen.gone >= 1.0f )
		return true;

	const drawing_eye live = out;
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.camera_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			float share = chunk.ids [ r ] == seen.live ? 0.0f : shots_share ( in, seen, chunk.ids [ r ] );
			drawing_eye other;

			if ( share <= 0.0f )
				continue;

			drawing_eye_read ( in, { chunk.ids [ r ], world::scene_key ( in, chunk.ids [ r ] ) }, other );
			drawing_eye_mix ( live, other, share, out );

		}

	}

	out.turn = stock::normalize ( out.turn );

	return true;

}

void play::drawing_eye_mix ( const drawing_eye& live, const drawing_eye& other, float share, drawing_eye& out ) {

	const float* from [ DRAWING_EYE_MIXED ] = { &live.field_y, &live.near, &live.far, &live.shift [ 0 ], &live.shift [ 1 ], &live.post.exposure, &live.post.bloom, &live.post.bloom_threshold, &live.post.bloom_spread, &live.post.vignette, &live.post.saturation, &live.post.contrast, &live.post.smoothing, &live.post.sharpness, &live.post.lens.bend, &live.post.lens.wide, &live.post.lens.fringe };
	const float* to [ DRAWING_EYE_MIXED ] = { &other.field_y, &other.near, &other.far, &other.shift [ 0 ], &other.shift [ 1 ], &other.post.exposure, &other.post.bloom, &other.post.bloom_threshold, &other.post.bloom_spread, &other.post.vignette, &other.post.saturation, &other.post.contrast, &other.post.smoothing, &other.post.sharpness, &other.post.lens.bend, &other.post.lens.wide, &other.post.lens.fringe };
	float* into [ DRAWING_EYE_MIXED ] = { &out.field_y, &out.near, &out.far, &out.shift [ 0 ], &out.shift [ 1 ], &out.post.exposure, &out.post.bloom, &out.post.bloom_threshold, &out.post.bloom_spread, &out.post.vignette, &out.post.saturation, &out.post.contrast, &out.post.smoothing, &out.post.sharpness, &out.post.lens.bend, &out.post.lens.wide, &out.post.lens.fringe };
	float side = stock::dot ( live.turn, other.turn ) < 0.0f ? -1.0f : 1.0f;

	for ( int32_t i = 0; i < DRAWING_EYE_MIXED; i++ )
		*into [ i ] += ( *to [ i ] - *from [ i ] ) * share;

	if ( live.post.lens.half_high > 0.0f || other.post.lens.half_high > 0.0f )
		out.post.lens.half_high = out.flat > 0.0f || out.shift [ 0 ] != 0.0f || out.shift [ 1 ] != 0.0f ? 0.0f : stock::tan ( out.field_y * stock::pi_float / 360.0f );

	for ( int32_t i = 0; i < 4; i++ )
		out.background [ i ] += ( other.background [ i ] - live.background [ i ] ) * share;

	if ( live.flat > 0.0f && other.flat > 0.0f )
		out.flat += ( other.flat - live.flat ) * share;

	out.place = out.place + ( other.place - live.place ) * share;
	out.turn.x += ( other.turn.x * side - live.turn.x ) * share;
	out.turn.y += ( other.turn.y * side - live.turn.y ) * share;
	out.turn.z += ( other.turn.z * side - live.turn.z ) * share;
	out.turn.w += ( other.turn.w * side - live.turn.w ) * share;

}

void play::drawing_look_read ( const world::world& in, world::entity one, drawing_eye& out ) {

	lathe::post_3d post;
	lathe::exposure_3d exposure;
	lathe::grading_3d grading;
	lathe::hues_3d hues;
	lathe::lens_3d glass;
	lathe::crease_3d creases;
	lathe::focus_3d focus;
	lathe::motion_3d motion;
	lathe::mirror_3d mirror;
	lathe::spill_3d spill;

	if ( world::cells_read ( in, one, in.types.post_3d, post ) )
		drawing_post_read ( in, post, out.post );

	if ( world::cells_read ( in, one, in.types.exposure_3d, exposure ) )
		drawing_exposure_read ( exposure, out.post.eye );

	if ( world::cells_read ( in, one, in.types.grading_3d, grading ) )
		drawing_grading_read ( in, grading, out.post.grading );

	if ( world::cells_read ( in, one, in.types.hues_3d, hues ) ) {

		stock::bytes_copy ( out.post.grading.hues, &hues, sizeof ( hues ) );
		out.post.grading.on = true;

	}

	if ( world::cells_read ( in, one, in.types.lens_3d, glass ) )
		drawing_lens_read ( glass, out.field_y, out.post.lens );

	if ( world::cells_read ( in, one, in.types.crease_3d, creases ) ) {

		out.post.crease.strength = stock::clamp ( creases.strength, 0.0f, 4.0f );
		out.post.crease.reach = stock::clamp ( creases.reach, 0.01f, 100.0f );
		out.post.crease.bounce = stock::clamp ( creases.bounce, 0.0f, 4.0f );
		out.post.crease.rays_reach = stock::clamp ( creases.rays_reach, 0.0f, 1000.0f );

	}

	if ( world::cells_read ( in, one, in.types.focus_3d, focus ) && out.flat <= 0.0f )
		drawing_focus_read ( in, focus, out, out.post.focus );

	if ( world::cells_read ( in, one, in.types.motion_3d, motion ) ) {

		out.post.motion.shutter = stock::clamp ( motion.blur, 0.0f, 16.0f ) / stock::clamp ( out.photo.shutter, 0.01f, 100000.0f );
		out.post.motion.camera = stock::clamp ( motion.camera, 0.0f, 1.0f );
		out.post.motion.most = stock::clamp ( motion.most, 0.0f, 0.05f );
		out.post.motion.steps = static_cast < int32_t > ( stock::clamp < uint32_t > ( motion.steps, 4, 64 ) );

	}

	if ( world::cells_read ( in, one, in.types.spill_3d, spill ) ) {

		out.post.spill.strength = stock::clamp ( spill.strength, 0.0f, 4.0f );
		out.post.spill.rays = stock::clamp ( spill.rays, 0.0f, 1.0f );
		out.post.spill.reach = stock::clamp ( spill.reach, 1.0f, 100000.0f );

	}

	if ( world::cells_read ( in, one, in.types.mirror_3d, mirror ) ) {

		out.post.mirror.strength = stock::clamp ( mirror.strength, 0.0f, 1.0f );
		out.post.mirror.reach = stock::clamp ( mirror.reach, 0.1f, 1000.0f );
		out.post.mirror.thick = stock::clamp ( mirror.thick, 0.001f, 100.0f );
		out.post.mirror.rough = stock::clamp ( mirror.rough, 0.05f, 1.0f );
		out.post.mirror.rays = stock::clamp ( mirror.rays, 0.0f, 1.0f );
		out.post.mirror.rays_reach = stock::clamp ( mirror.rays_reach, 1.0f, 100000.0f );
		out.post.mirror.rays_rough = stock::clamp ( mirror.rays_rough, 0.05f, 1.0f );

	}

}

void play::drawing_eye_read ( world::world& in, const drawing_seat& from, drawing_eye& out ) {

	world::placed_transform placed = drawing_place ( in, from.one );
	lathe::camera_3d lens;
	lathe::detail_3d detail;
	lathe::resolution_3d resolution;

	world::cells_read ( in, from.one, in.types.camera_3d, lens );
	shaking_frame ( in, from.one, placed.position, placed.rotation );
	kicking_frame ( in, from.one, placed.position, placed.rotation );
	out.place = placed.position;
	out.turn = placed.rotation;
	out.field_y = lens.field_y > 1.0f && lens.field_y < 179.0f ? lens.field_y : 60.0f;
	out.near = lens.near > 0.0f ? lens.near : 0.1f;
	out.far = lens.far > out.near ? lens.far : out.near * 10000.0f;
	stock::bytes_copy ( out.background, &lens.background, 16 );
	out.post = graphics::post_settings ( );
	out.post.smoothing = 1.0f;
	out.photo = lathe::photo_3d ( );
	world::cells_read ( in, from.one, in.types.photo_3d, out.photo );

	if ( world::cells_read ( in, from.one, in.types.detail_3d, detail ) ) {

		out.detail.error = stock::clamp ( detail.error, 0.0f, 64.0f );
		out.detail.fade = stock::clamp ( detail.fade, 0.0f, 1.0f );
		out.detail.hide = detail.hide;

	}

	if ( world::cells_read ( in, from.one, in.types.resolution_3d, resolution ) ) {

		out.scaling.scale = stock::clamp ( resolution.scale, SCALING_LEAST, 1.0f );
		out.scaling.least = stock::clamp ( resolution.least, SCALING_LEAST, 1.0f );
		out.scaling.rate = stock::clamp ( resolution.rate, 0.0f, 1000.0f );
		out.scaling.sharp = stock::clamp ( resolution.sharp, 0.0f, 1.0f );

	}

	out.flat = stock::max ( lens.height, 0.0f );
	drawing_look_read ( in, from.one, out );
	zones_blend ( in, from.one, out );
	out.shift [ 0 ] = lens.shift.x;
	out.shift [ 1 ] = lens.shift.y;
	stock::bytes_copy ( out.part, &lens.view, 16 );
	flatten_lens ( in, from.one, out.flat );

	if ( out.flat <= 0.0f )
		out.near *= handing_near ( in, from.one );

	if ( out.flat > 0.0f || lens.shift.x != 0.0f || lens.shift.y != 0.0f )
		out.post.lens.half_high = 0.0f;

	out.camera = from.key + 1;
	out.seer = from.one;
	out.sees = framing_sees ( in, from.one );

}

void play::drawing_post_read ( const world::world& in, const lathe::post_3d& from, graphics::post_settings& out ) {

	out.exposure = stock::clamp ( from.exposure, -16.0f, 16.0f );
	out.tone = from.tone <= lathe::POST_3D_TRUE_HUE ? static_cast < int32_t > ( from.tone ) : POST_TONE_NONE;
	out.bloom = stock::clamp ( from.bloom, 0.0f, 16.0f );
	out.bloom_threshold = stock::max ( from.bloom_threshold, 0.0f );
	out.vignette = stock::clamp ( from.vignette, 0.0f, 1.0f );
	out.saturation = stock::clamp ( from.saturation, 0.0f, 4.0f );
	out.contrast = stock::clamp ( from.contrast, 0.0f, 4.0f );
	out.anti_aliasing = static_cast < int32_t > ( stock::min < uint32_t > ( from.anti_aliasing, POST_TEMPORAL ) );
	out.see_through = from.see_through == lathe::POST_3D_MIXED ? POST_MIXED : POST_SORTED;
	out.smoothing = stock::clamp ( from.smoothing, 0.0f, 1.0f );
	out.sharpness = stock::clamp ( from.sharpness, 0.0f, 1.0f );
	out.grain = stock::clamp ( from.grain, 0.0f, 1.0f );
	out.grain_size = stock::clamp ( from.grain_size, 0.1f, 100.0f );
	out.bloom_spread = stock::clamp ( from.bloom_spread, 0.0f, 1.0f );
	out.bloom_tint [ 0 ] = gpu::format_srgb_decode ( from.bloom_color.x );
	out.bloom_tint [ 1 ] = gpu::format_srgb_decode ( from.bloom_color.y );
	out.bloom_tint [ 2 ] = gpu::format_srgb_decode ( from.bloom_color.z );
	out.dirt_strength = stock::max ( from.dirt_strength, 0.0f );
	out.dirt = stock::name ( world::cells_text ( in, from.dirt ) );
	out.bloom_shape = stock::name ( world::cells_text ( in, from.bloom_shape ) );
	out.bloom_shape_size = stock::clamp ( from.bloom_shape_size, 0.01f, 2.0f );

}

void play::drawing_exposure_read ( const lathe::exposure_3d& from, graphics::exposure_settings& out ) {

	out.automatic = from.automatic;
	out.least = stock::clamp ( from.least, -16.0f, 16.0f );
	out.most = stock::clamp ( from.most, out.least, 16.0f );
	out.low_share = stock::clamp ( from.low_share, 0.0f, 1.0f );
	out.high_share = stock::clamp ( from.high_share, 0.0f, 1.0f );
	out.brighten = stock::max ( from.brighten, 0.0f );
	out.darken = stock::max ( from.darken, 0.0f );
	out.shadows = stock::clamp ( from.shadows, 0.0f, 1.0f );
	out.highlights = stock::clamp ( from.highlights, 0.0f, 1.0f );
	out.dim = stock::clamp ( from.dim, -16.0f, 16.0f );
	out.bright = stock::clamp ( from.bright, -16.0f, 16.0f );
	out.span = stock::clamp ( from.span, 0.01f, 16.0f );

}

void play::drawing_lens_read ( const lathe::lens_3d& from, float field_y, graphics::lens_settings& out ) {

	out.bend = stock::clamp ( from.bend, -1.0f, 1.0f );
	out.wide = stock::clamp ( from.wide, 0.0f, 1.0f );
	out.fringe = stock::clamp ( from.fringe, 0.0f, 10.0f );
	out.half_high = stock::tan ( field_y * stock::pi_float / 360.0f );

}

void play::drawing_grading_read ( const world::world& in, const lathe::grading_3d& from, graphics::grading_settings& out ) {

	out.temperature = from.temperature;
	out.tint = from.tint;
	stock::bytes_copy ( out.mix [ 0 ], &from.red, 12 );
	stock::bytes_copy ( out.mix [ 1 ], &from.green, 12 );
	stock::bytes_copy ( out.mix [ 2 ], &from.blue, 12 );
	stock::bytes_copy ( out.lift, &from.lift, 12 );
	stock::bytes_copy ( out.gamma, &from.gamma, 12 );
	stock::bytes_copy ( out.gain, &from.gain, 12 );
	stock::bytes_copy ( out.dark, &from.dark, 16 );
	stock::bytes_copy ( out.bright, &from.bright, 16 );
	out.balance = from.balance;
	out.table_share = from.table_share;
	out.table = stock::name ( world::cells_text ( in, from.table ) );
	out.on = true;

}

void play::drawing_eye_matrix ( const drawing_eye& eye, float aspect, float* view_projection ) {

	stock::vector3 forward = stock::rotate ( eye.turn, { 0.0f, 0.0f, -1.0f } );
	stock::vector3 up = stock::rotate ( eye.turn, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 0.0f }, forward, up );
	float wide = aspect > 0.0f ? aspect : 1.0f;
	float half = eye.flat * 0.5f;
	stock::matrix4 lens = eye.flat > 0.0f ? stock::orthographic ( -half * wide, half * wide, -half, half, eye.near, eye.far ) : stock::perspective ( eye.field_y * stock::pi_float / 180.0f, wide, eye.near, eye.far );
	for ( stock::vector4& column : lens.columns ) {

		column.x -= 2.0f * eye.shift [ 0 ] * column.w;
		column.y -= 2.0f * eye.shift [ 1 ] * column.w;

	}

	stock::matrix4 both = lens * look;

	stock::bytes_copy ( view_projection, &both, 64 );

}

void play::drawing_scene_view ( world::world& in, const drawing_eye& eye, float aspect, graphics::scene_keep& kept ) {

	solids_gather ( in, kept.standing );
	drawing_view_fill ( in, eye, aspect, kept, kept.view );

}

uint64_t play::drawing_game ( graphics::scene_keep& kept ) {

	if ( kept.number == 0 )
		kept.number = graphics::batches_change ( );

	return kept.number;

}

void play::drawing_apart ( uint64_t game, graphics::scene_view& out ) {

	for ( graphics::mesh_lamp& lamp : out.light.lamps )
		lamp.key = stock::hash_bytes ( &lamp.key, sizeof ( lamp.key ), game );

	for ( graphics::surround_item& room : out.surrounds )
		room.id = stock::hash_bytes ( &room.id, sizeof ( room.id ), game );

}

void play::drawing_view_fill ( world::world& in, const drawing_eye& eye, float aspect, graphics::scene_keep& kept, graphics::scene_view& out ) {

	uint64_t game = drawing_game ( kept );
	lathe::tick clock;

	graphics::canvas_scene_clear ( out );
	drawing_eye_matrix ( eye, aspect, out.view_projection );

	for ( int32_t i = 0; i < 3; i++ )
		out.eye [ i ] = 0.0f;

	gpu::format_srgb_light ( eye.background, out.clear );

	out.post = eye.post;
	out.detail = eye.detail;
	out.scaling = eye.scaling;
	out.camera = stock::hash_bytes ( &eye.camera, sizeof ( eye.camera ), game );
	drawing_light ( in, eye.place, eye.photo, out.light );
	out.light.sees = eye.sees;
	drawing_shared_gather ( in, out.shared );
	drawing_wind_read ( in, eye.place, out.wind );
	out.light.time = static_cast < float > ( drawing_seconds ( in, 0.0 ) );
	out.light.slanted = DRAWING_SLANTED;
	out.standing = &kept.standing;
	drawing_files_gather ( in, eye.place, eye.sees, kept.models, out.items );
	handing_gather ( in, eye, out.items );
	sloshing_gather ( in, eye.place, eye.sees, out.items );
	trailing_gather ( in, eye.place, eye.sees, out.ribbons, out.items );
	plotting_gather ( in, eye.place, eye.sees, game, out.shaped, out.items );
	cording_gather ( in, eye.place, eye.sees, game, out.cords, out.items );
	rope_looks_gather ( in, eye.place, eye.sees, out.items );
	drape_looks_gather ( in, eye.place, eye.sees, out.items );
	pour_looks_gather ( in, eye.place, eye.sees, out.items );
	break_looks_gather ( in, eye.place, eye.sees, out.items );
	carve_looks_gather ( in, eye.place, eye.sees, out.items );
	ground_looks_gather ( in, eye.place, eye.sees, out.items );
	rowing_gather ( in, eye.place, eye.sees, out.items );
	singling_gather ( in, eye.place, eye.sees, out.items );
	watering_gather ( in, eye.place, eye.sees, game, out );
	decals_gather ( in, eye.place, eye.sees, out.decals );
	splats_gather ( in, eye.place, eye.sees, out.splats );
	filtering_gather ( in, eye, out.filters );
	filtering_passes ( in, eye, out.passes );
	livening_gather ( in, out.living );
	livening_herds ( in, out.herds );
	flaring_gather ( in, eye, out.flares, out.flare );
	hazing_gather ( in, eye, static_cast < double > ( out.light.time ), out.haze );
	clouding_gather ( in, eye, static_cast < double > ( out.light.time ), out.clouds );
	surrounding_gather ( in, eye, out.surrounds );
	silvering_gather ( in, eye, out.silvers );
	charting_view ( in, out );
	drawing_apart ( game, out );
	drawing_sprites_gather ( in, eye.place, stock::rotate ( eye.turn, { 0.0f, 0.0f, -1.0f } ), eye.sees, out.items );
	drawing_particles_gather ( in, eye.place, stock::rotate ( eye.turn, { 0.0f, 0.0f, -1.0f } ), 0.0, eye.sees, out.items, drawing_smear_of ( eye ) );
	pixeling_gather ( in, eye.place, eye.sees, out );

	out.running = world::cells_resource ( in, in.types.tick, clock ) && clock.number > 0;

	if ( in.last && ( eye.post.motion.shutter > 0.0f || eye.post.anti_aliasing == POST_TEMPORAL ) && world::cells_resource ( in, in.types.tick, clock ) ) {

		out.moved_over = eye.post.motion.shutter > 0.0f ? static_cast < double > ( eye.post.motion.shutter ) : clock.step;
		drawing_movers_gather ( in, eye, out.moved_over, clock.step, out.movers );

	}

}

void play::drawing_item_place ( world::world& in, world::entity one, const stock::vector3d& origin, graphics::mesh_item& item ) {

	drawing_mover_place ( drawing_place ( in, one ), origin, item.model );
	item.layers = drawing_layers ( in, one );
	item.mark = marking_number ( in, one );
	item.order = drawing_order ( in, one );
	charting_drawn ( in, one, item );

}

void play::drawing_sprites_gather ( world::world& in, const stock::vector3d& origin, const stock::vector3& forward, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	flats_gather ( in, origin, sees, out );
	paneling_gather ( in, origin, sees, out );

	if ( in.types.sprite_3d < 0 )
		return;

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.sprite_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];

			if ( !framing_shown ( in, one, sees ) )
				continue;

			lathe::sprite_3d sprite;
			graphics::mesh_item item;

			world::cells_read ( in, one, in.types.sprite_3d, sprite );
			gpu::format_srgb_light ( &sprite.color.x, item.color );
			item.shape = graphics::solid::CARD;
			item.rough = 0.8f;
			item.casts = sprite.shadows;
			item.crisp = !sprite.smooth;
			item.picture = stock::name ( world::cells_text ( in, sprite.picture ) );
			item.cutout = stock::clamp ( sprite.cutout, 0.0f, 1.0f );
			item.layers = drawing_layers ( in, one );
			item.mark = marking_number ( in, one );
			item.order = drawing_order ( in, one );

			world::placed_transform placed = drawing_place ( in, one );

			flats_depth ( in, one, placed, item );
			drawing_sprite_place ( placed, origin, forward, sprite.facing, &sprite.size.x, &sprite.pivot.x, item );
			out.push ( item );

		}

	}

}

double play::drawing_seconds ( const world::world& in, double fallback ) {

	lathe::tick clock;
	bool ticked = world::cells_resource ( in, in.types.tick, clock );

	return ticked && clock.number > 0 && clock.step > 0.0 ? static_cast < double > ( clock.number ) * clock.step : fallback;

}

void play::drawing_particles_gather ( world::world& in, const stock::vector3d& origin, const stock::vector3& forward, double fallback, uint32_t sees, stock::list < graphics::mesh_item >& out, const drawing_smear& smear ) {

	if ( in.types.particles_3d < 0 )
		return;

	double now = drawing_seconds ( in, fallback );
	world::query_walk walk;
	world::query_chunk chunk;
	graphics::wind_state air;
	bool felt = false;

	while ( world::query_each ( in, in.types.particles_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::particles_3d particles;
			drawing_emitter made;

			world::cells_read ( in, one, in.types.particles_3d, particles );

			if ( !particles.playing || !framing_shown ( in, one, sees ) )
				continue;

			stock::bytes_copy ( made.start, &particles.start, 16 );
			stock::bytes_copy ( made.end, &particles.end, 16 );
			stock::bytes_copy ( made.numbers, &particles.size_start, 28 );
			made.blend = particles.blend;
			made.most = particles.most;
			made.layers = drawing_layers ( in, one );
			made.order = drawing_order ( in, one );
			world::ramp_read ( reinterpret_cast < const uint8_t* > ( &particles.color_over_life ), made.over_life );
			made.picture = stock::name ( world::cells_text ( in, particles.picture ) );
			made.key = world::scene_key ( in, one );
			made.placed = drawing_place ( in, one );
			made.smear = smear;
			made.wind = stock::max ( particles.wind, 0.0f );

			if ( made.wind > 0.0f && !felt )
				drawing_wind_read ( in, origin, air );

			felt = felt || made.wind > 0.0f;
			made.air = air;
			drawing_emitter_spawn ( made, origin, forward, now, out );

		}

	}

}

play::drawing_smear play::drawing_smear_of ( const drawing_eye& eye ) {

	drawing_smear out;

	out.open = eye.post.motion.shutter;
	out.flat = eye.flat > 0.0f;
	out.most = eye.post.motion.most * ( out.flat ? eye.flat : 2.0f * stock::tan ( eye.field_y * stock::pi_float / 360.0f ) );

	return out;

}

void play::drawing_smear_card ( const stock::vector3& went, const stock::vector3& forward, float depth, float size, const drawing_smear& smear, graphics::mesh_item& item ) {

	stock::vector3 seen = went - forward * stock::dot ( went, forward );
	float far = stock::length ( seen );
	float most = smear.flat ? smear.most : smear.most * stock::max ( depth, 0.0f );

	if ( !( far > 0.0001f ) || !( size > 0.0001f ) || !( most > 0.0f ) )
		return;

	stock::vector3 way = seen * ( 1.0f / far );
	float reach = stock::min ( far, most );
	float grown = reach / size;

	for ( int32_t column = 0; column < 2; column++ ) {

		float* axis = item.model + column * 4;
		float along = ( axis [ 0 ] * way.x + axis [ 1 ] * way.y + axis [ 2 ] * way.z ) * grown;

		axis [ 0 ] += way.x * along;
		axis [ 1 ] += way.y * along;
		axis [ 2 ] += way.z * along;

	}

	item.model [ 12 ] -= way.x * reach * 0.5f;
	item.model [ 13 ] -= way.y * reach * 0.5f;
	item.model [ 14 ] -= way.z * reach * 0.5f;
	item.color [ 3 ] *= 1.0f / ( 1.0f + grown );

}

float play::drawing_carried ( float age ) {

	return age - ( 1.0f - stock::exp ( -age * DRAWING_WIND_TAKES ) ) / DRAWING_WIND_TAKES;

}

void play::drawing_emitter_spawn ( const drawing_emitter& made, const stock::vector3d& origin, const stock::vector3& forward, double now, stock::list < graphics::mesh_item >& out ) {

	float rate = stock::min ( made.numbers [ 2 ], DRAWING_PARTICLE_RATE_MOST );
	float life = made.numbers [ 3 ];

	if ( !stock::is_finite ( made.numbers [ 2 ] ) || !( rate > 0.0f ) || !( life > 0.0f ) || now < 0.0 )
		return;

	int64_t last = static_cast < int64_t > ( stock::floor ( now * static_cast < double > ( rate ) ) );
	int64_t first = static_cast < int64_t > ( stock::max ( 0.0, stock::ceil ( ( now - static_cast < double > ( life ) ) * static_cast < double > ( rate ) ) ) );
	int64_t most = stock::clamp < int64_t > ( static_cast < int64_t > ( made.most ), 0, TYPES_PARTICLES_MOST );

	first = stock::max ( first, last - most + 1 );

	stock::vector3 up = stock::rotate ( made.placed.rotation, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 side = stock::abs ( up.y ) > 0.99f ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::normalize ( stock::cross ( up, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3 other = stock::cross ( up, side );
	float cone = stock::clamp ( made.numbers [ 5 ], 0.0f, 180.0f ) * stock::pi_float / 180.0f;
	const float pivot [ 2 ] = { 0.5f, 0.5f };

	for ( int64_t i = first; i <= last; i++ ) {

		float age = static_cast < float > ( now - static_cast < double > ( i ) / static_cast < double > ( rate ) );

		if ( age < 0.0f || age >= life )
			continue;

		stock::random_state dice = stock::random_seeded ( stock::lookup_mix ( made.key ^ ( static_cast < uint64_t > ( i ) * 0x9E3779B97F4A7C15ull ) ) );
		float tilt = cone * stock::sqrt ( stock::random_unit ( dice ) );
		float around = 2.0f * stock::pi_float * stock::random_unit ( dice );
		float pace = made.numbers [ 4 ] * stock::random_between ( dice, 0.8f, 1.2f );
		stock::vector3 heading = up * stock::cos ( tilt ) + ( side * stock::cos ( around ) + other * stock::sin ( around ) ) * stock::sin ( tilt );
		float share = age / life;
		float size = made.numbers [ 0 ] + ( made.numbers [ 1 ] - made.numbers [ 0 ] ) * share;
		world::placed_transform spot;
		graphics::mesh_item item;

		spot.position = { made.placed.position.x + static_cast < double > ( heading.x * pace * age ), made.placed.position.y + static_cast < double > ( heading.y * pace * age - 0.5f * made.numbers [ 6 ] * age * age ), made.placed.position.z + static_cast < double > ( heading.z * pace * age ) };

		float air [ 2 ] = { };

		if ( made.wind > 0.0f ) {

			const double at [ 3 ] = { spot.position.x, spot.position.y, spot.position.z };
			float carried = made.wind * drawing_carried ( age );

			graphics::wind_air ( made.air, at, air );
			spot.position.x += static_cast < double > ( air [ 0 ] * carried );
			spot.position.z += static_cast < double > ( air [ 1 ] * carried );

		}

		float tint [ 4 ] = { };

		world::ramp_sample ( made.over_life, share, tint );

		for ( int32_t c = 0; c < 4; c++ )
			item.color [ c ] = ( made.start [ c ] + ( made.end [ c ] - made.start [ c ] ) * share ) * tint [ c ];

		gpu::format_srgb_light ( item.color, item.color );

		if ( made.blend == TYPES_PARTICLES_ADD ) {

			for ( int32_t c = 0; c < 3; c++ ) {

				item.glow [ c ] = item.color [ c ];
				item.color [ c ] = 0.0f;

			}

		}

		const float sizes [ 2 ] = { size, size };

		item.shape = graphics::solid::CARD;
		item.picture = made.picture;
		item.round = made.picture.empty ( );
		item.blend = made.blend == TYPES_PARTICLES_ADD ? MESH_BLEND_ADD : MESH_BLEND_ALPHA;
		item.casts = false;
		item.rough = 0.9f;
		item.layers = made.layers;
		item.order = made.order;
		drawing_sprite_place ( spot, origin, forward, TYPES_SPRITE_CAMERA, sizes, pivot, item );

		if ( made.smear.open > 0.0f ) {

			float young = stock::max ( 0.0f, age - made.smear.open );
			stock::vector3 went = heading * ( pace * ( age - young ) );
			float depth = item.model [ 12 ] * forward.x + item.model [ 13 ] * forward.y + item.model [ 14 ] * forward.z;

			float carried = made.wind * ( drawing_carried ( age ) - drawing_carried ( young ) );

			went.x += air [ 0 ] * carried;
			went.y -= 0.5f * made.numbers [ 6 ] * ( age * age - young * young );
			went.z += air [ 1 ] * carried;
			drawing_smear_card ( went, forward, depth, size, made.smear, item );

		}

		out.push ( item );

	}

}

void play::drawing_sprite_place ( const world::placed_transform& placed, const stock::vector3d& origin, const stock::vector3& forward, uint32_t facing, const float* size, const float* pivot, graphics::mesh_item& item ) {

	stock::vector3 across = stock::rotate ( placed.rotation, { 1.0f, 0.0f, 0.0f } );
	stock::vector3 upward = stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 front = stock::rotate ( placed.rotation, { 0.0f, 0.0f, 1.0f } );
	stock::vector3 back = stock::normalize ( stock::vector3 { -forward.x, -forward.y, -forward.z } );

	if ( facing == TYPES_SPRITE_CAMERA ) {

		stock::vector3 sky = stock::abs ( back.y ) > 0.99f ? stock::vector3 { 0.0f, 0.0f, -1.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };

		front = back;
		across = stock::normalize ( stock::cross ( sky, front ) );
		upward = stock::cross ( front, across );

	} else if ( facing == TYPES_SPRITE_UPRIGHT ) {

		stock::vector3 level = { back.x, 0.0f, back.z };

		front = stock::length ( level ) > 0.0001f ? stock::normalize ( level ) : stock::vector3 { 0.0f, 0.0f, 1.0f };
		upward = { 0.0f, 1.0f, 0.0f };
		across = stock::cross ( upward, front );

	}

	float wide = size [ 0 ] * placed.scale.x;
	float high = size [ 1 ] * placed.scale.y;
	stock::vector3 shift = across * ( ( 0.5f - pivot [ 0 ] ) * wide ) + upward * ( ( 0.5f - pivot [ 1 ] ) * high );
	stock::matrix4 model;

	model.columns [ 0 ] = { across.x * wide, across.y * wide, across.z * wide, 0.0f };
	model.columns [ 1 ] = { upward.x * high, upward.y * high, upward.z * high, 0.0f };
	model.columns [ 2 ] = { front.x, front.y, front.z, 0.0f };
	model.columns [ 3 ] = { static_cast < float > ( placed.position.x - origin.x ) + shift.x, static_cast < float > ( placed.position.y - origin.y ) + shift.y, static_cast < float > ( placed.position.z - origin.z ) + shift.z, 1.0f };
	stock::bytes_copy ( item.model, &model, 64 );

}

void play::drawing_files_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, graphics::model_batch& kept, stock::list < graphics::mesh_item >& out ) {

	kept.used = 0;

	if ( in.types.model_3d < 0 )
		return;

	world::query_walk walk;
	world::query_chunk chunk;
	still_models_pass pass;

	while ( world::query_each ( in, in.types.model_3d, walk, chunk ) ) {

		const world::table& rows = in.tables [ chunk.table_index ];

		if ( handing_apart ( in, rows ) )
			continue;

		if ( world::table_column_of ( rows, in.types.pixel_3d ) != TABLE_NO_COLUMN && world::table_column_of ( rows, in.types.liquid_3d ) == TABLE_NO_COLUMN )
			continue;

		if ( still_models_table ( in, rows ) ) {

			still_models_put ( still_models_block ( in, chunk, pass, kept ), origin, sees, out );

			continue;

		}

		for ( int32_t r = 0; r < chunk.count; r++ )
			drawing_file_read ( in, chunk.ids [ r ], origin, sees, out );

	}

}

void play::drawing_file_read ( world::world& in, world::entity one, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	lathe::model_3d model;
	lathe::mesh_3d mesh;
	graphics::mesh_item item;
	graphics::mesh_item held;

	if ( !world::cells_read ( in, one, in.types.model_3d, model ) )
		return;

	item.file = stock::name ( world::cells_text ( in, model.path ) );

	if ( item.file.empty ( ) || !framing_shown ( in, one, sees ) )
		return;

	if ( world::cells_read ( in, one, in.types.mesh_3d, mesh ) )
		gpu::format_srgb_light ( &mesh.color.x, item.color );

	drawing_material ( in, one, item );
	drawing_item_place ( in, one, origin, item );
	drawing_clip_read ( in, one, item );
	characters_drawn ( in, one, item );

	if ( stepping_split ( in, one, item, held ) ) {

		morphs_drawn ( in, one, held );

		if ( coating_split ( in, one, held, out ) )
			out.push ( stock::move ( held ) );

	}

	morphs_drawn ( in, one, item );
	sloshing_drawn ( in, one, item );

	if ( coating_split ( in, one, item, out ) )
		out.push ( stock::move ( item ) );

}

graphics::solid play::drawing_shape ( uint32_t shape ) {

	return shape <= lathe::MESH_3D_CARD ? static_cast < graphics::solid > ( shape ) : graphics::solid::CUBE;

}

bool play::drawing_material ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::material_3d material;

	if ( world::cells_read ( in, one, in.types.material_3d, material ) ) {

		item.material = stock::name ( world::cells_text ( in, material.file ) );
		stock::bytes_copy ( item.own, &material.own, 16 );

	}

	valuing_drawn ( in, one, item );
	finishing_drawn ( in, one, item );

	return !item.material.empty ( );

}

bool play::drawing_solid_read ( world::world& in, world::entity one, const stock::vector3d& origin, uint32_t sees, graphics::mesh_item& out ) {

	lathe::mesh_3d mesh;

	if ( world::world_has ( in, one, in.types.model_3d ) || !world::cells_read ( in, one, in.types.mesh_3d, mesh ) || !framing_shown ( in, one, sees ) )
		return false;

	out.shape = drawing_shape ( mesh.shape );
	out.metal = mesh.metal;
	out.rough = mesh.rough;
	gpu::format_srgb_light ( &mesh.color.x, out.color );

	if ( drawing_material ( in, one, out ) ) {

		out.metal = 1.0f;
		out.rough = 1.0f;

	}

	drawing_item_place ( in, one, origin, out );

	return true;

}

void play::drawing_clip_read ( world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::animation_3d clip;

	if ( !world::cells_read ( in, one, in.types.animation_3d, clip ) )
		return;

	item.animated = true;
	item.clip = stock::name ( world::cells_text ( in, clip.clip ) );
	item.clip_time = clip.start + clip.time;
	item.loop = clip.loop;

}

void play::drawing_light ( world::world& in, const stock::vector3d& origin, const lathe::photo_3d& photo, graphics::mesh_light& out ) {

	float shown = photometry_shown ( photo );

	out.lamps.clear ( );
	out.origin [ 0 ] = origin.x;
	out.origin [ 1 ] = origin.y;
	out.origin [ 2 ] = origin.z;

	world::entity sky = drawing_sky_read ( in, shown, out );

	drawing_fog_read ( in, out.fog );

	if ( in.types.light_3d < 0 )
		return;

	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = 0;
	bool any = false;
	world::entity lit;

	while ( world::query_each ( in, in.types.light_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			lathe::light_3d light;

			world::cells_read ( in, one, in.types.light_3d, light );
			gpu::format_srgb_light ( &light.color.x, &light.color.x );

			graphics::mesh_lamp found;
			world::placed_transform placed = drawing_place ( in, one );
			stock::vector3 toward = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } );
			stock::vector3 across = stock::rotate ( placed.rotation, { 1.0f, 0.0f, 0.0f } );

			if ( light.kind == lathe::LIGHT_3D_POINT || light.kind == lathe::LIGHT_3D_SPOT || light.kind == lathe::LIGHT_3D_AREA ) {

				found.key = key;
				found.position [ 0 ] = static_cast < float > ( placed.position.x - origin.x );
				found.position [ 1 ] = static_cast < float > ( placed.position.y - origin.y );
				found.position [ 2 ] = static_cast < float > ( placed.position.z - origin.z );
				found.range = stock::max ( light.range, 0.0f );
				found.layers = light.layers;
				found.casters = light.casters;
				found.contact = stock::clamp ( light.contact, 0.0f, 10.0f );
				found.kind = light.kind == lathe::LIGHT_3D_AREA ? MESH_LAMP_PANEL : light.kind == lathe::LIGHT_3D_SPOT ? MESH_LAMP_SPOT : MESH_LAMP_POINT;
				stock::bytes_copy ( found.across, &across, 12 );
				found.half_wide = stock::abs ( light.size.x * placed.scale.x ) * 0.5f;
				found.half_high = stock::abs ( light.size.y * placed.scale.y ) * 0.5f;
				found.form = static_cast < int32_t > ( stock::min < uint32_t > ( light.shape, lathe::LIGHT_3D_BALL ) );
				found.wide = stock::clamp ( light.wide, 0.0f, 90.0f ) * 0.5f;
				found.toward [ 0 ] = toward.x;
				found.toward [ 1 ] = toward.y;
				found.toward [ 2 ] = toward.z;
				found.outer = stock::cos ( stock::clamp ( light.cone, 1.0f, 179.0f ) * 0.5f * stock::pi_float / 180.0f );
				found.inner = stock::cos ( stock::clamp ( stock::min ( light.inner, light.cone ), 0.0f, 179.0f ) * 0.5f * stock::pi_float / 180.0f );
				found.shadows = light.shadows && light.intensity > 0.0f;
				found.traced = light.traced;
				found.real = light.unit != lathe::LIGHT_3D_PLAIN;
				found.shade = stock::name ( world::cells_text ( in, light.shade ) );
				found.baked = charting_lamp ( in, one, found );
				found.spread = light.unit != lathe::LIGHT_3D_LUMENS ? 0.0f : light.kind == lathe::LIGHT_3D_SPOT ? ( 2.0f - found.outer - found.inner ) * 0.25f : 1.0f;
				photometry_light ( light, found, shown, found.color );
				found.weight = stock::sqrt ( found.position [ 0 ] * found.position [ 0 ] + found.position [ 1 ] * found.position [ 1 ] + found.position [ 2 ] * found.position [ 2 ] ) - found.range;
				out.lamps.push ( found );

				continue;

			}

			if ( any && key >= best )
				continue;

			out.sun [ 0 ] = toward.x;
			out.sun [ 1 ] = toward.y;
			out.sun [ 2 ] = toward.z;
			out.sun_layers = light.layers;
			out.sun_casters = light.casters;
			out.sun_contact = stock::clamp ( light.contact, 0.0f, 10.0f );
			out.sun_wide = stock::tan ( stock::clamp ( light.wide, 0.0f, 90.0f ) * 0.5f * stock::pi_float / 180.0f );
			out.sun_shade = stock::name ( world::cells_text ( in, light.shade ) );
			stock::bytes_copy ( out.sun_across, &across, 12 );
			out.sun_tile [ 0 ] = light.size.x;
			out.sun_tile [ 1 ] = light.size.y;
			out.sun_place [ 0 ] = placed.position.x;
			out.sun_place [ 1 ] = placed.position.y;
			out.sun_place [ 2 ] = placed.position.z;
			out.sun_shadows = light.shadows && light.intensity > 0.0f;
			out.sun_traced = light.traced;
			out.shadow_reach = stock::clamp ( light.shadow_reach, 1.0f, 10000.0f );
			out.rings = static_cast < int32_t > ( stock::clamp ( light.rings, 1u, static_cast < uint32_t > ( MESH_RINGS ) ) );
			out.ring_step = stock::clamp ( light.ring_step, 1.1f, 16.0f );
			out.ring_blend = stock::clamp ( light.ring_blend, 0.0f, 1.0f );
			out.ring_size = static_cast < int32_t > ( stock::clamp ( light.ring_size, MESH_RING_SIZE_LEAST, MESH_RING_SIZE_MOST ) );
			photometry_light ( light, found, shown, out.sun_color );
			lit = one;
			best = key;
			any = true;

		}

	}

	for ( int32_t i = 0; i < 3 && !any && !out.lamps.empty ( ); i++ )
		out.sun_color [ i ] = 0.0f;

	lathe::day_3d day;

	if ( any && world::cells_read ( in, lit, in.types.day_3d, day ) )
		heavens_apply ( day, drawing_seconds ( in, 0.0 ), out );

	airing_apply ( in, sky, out );
	drawing_lamps_order ( out.lamps );

}

void play::drawing_shared_gather ( world::world& in, stock::list < models::material_shared >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( in.types.shared_value >= 0 && world::query_each ( in, in.types.shared_value, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::shared_value from;
			models::material_shared made;

			world::cells_read ( in, chunk.ids [ r ], in.types.shared_value, from );

			const char* name = world::store_text ( in.data, reinterpret_cast < const world::store_handle& > ( from.name ) );

			made.name = stock::name ( name ? name : "" );
			stock::bytes_copy ( made.values, &from.value, 16 );
			out.push ( made );

		}

	}

}

void play::drawing_wind_read ( world::world& in, stock::vector3d eye, graphics::wind_state& out ) {

	const double from [ 3 ] = { eye.x, eye.y, eye.z };
	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = ~0ull;
	bool everywhere = false;

	while ( in.types.wind_3d >= 0 && world::query_each ( in, in.types.wind_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			lathe::wind_3d wind;

			world::cells_read ( in, one, in.types.wind_3d, wind );

			bool local = wind.reach > 0.0f;
			bool leads = local ? !everywhere && key < best : !everywhere || key < best;

			if ( !local && !leads )
				continue;

			world::placed_transform placed = drawing_place ( in, one );
			stock::vector3 toward = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } );
			float level = stock::sqrt ( toward.x * toward.x + toward.z * toward.z );
			float ways [ 2 ] = { level > 0.0001f ? toward.x / level : 0.0f, level > 0.0001f ? toward.z / level : 0.0f };
			float strength = stock::clamp ( wind.strength, 0.0f, 10.0f );

			if ( local ) {

				graphics::wind_blower near;

				near.place [ 0 ] = placed.position.x;
				near.place [ 1 ] = placed.position.y;
				near.place [ 2 ] = placed.position.z;
				near.reach = wind.reach;
				near.outward = stock::clamp ( wind.outward, 0.0f, 1.0f );
				near.strength = strength;
				near.speed = stock::max ( wind.speed, 0.0f );
				stock::bytes_copy ( near.toward, ways, sizeof ( ways ) );
				graphics::wind_near_add ( out, near, from );

			} else {

				stock::bytes_copy ( out.toward, ways, sizeof ( ways ) );
				out.strength = strength;
				out.speed = stock::max ( wind.speed, 0.0f );
				everywhere = true;

			}

			if ( !leads )
				continue;

			out.gusts = stock::clamp ( wind.gusts, 0.0f, 1.0f );
			out.turns = drawing_seconds ( in, 0.0 ) * static_cast < double > ( stock::clamp ( wind.pace, 0.0f, 10.0f ) );
			best = key;

		}

	}

}

void play::drawing_focus_read ( const world::world& in, const lathe::focus_3d& from, const drawing_eye& eye, graphics::focus_settings& out ) {

	world::entity target = world::cells_link ( in, from.target );

	out.distance = from.distance;

	if ( target.valid ( ) && world::entities_alive ( in.entities, target ) ) {

		stock::vector3d at = drawing_place ( in, target ).position;
		stock::vector3 gap = { static_cast < float > ( at.x - eye.place.x ), static_cast < float > ( at.y - eye.place.y ), static_cast < float > ( at.z - eye.place.z ) };

		out.distance = stock::dot ( gap, stock::rotate ( eye.turn, { 0.0f, 0.0f, -1.0f } ) );

	}

	out.distance = stock::clamp ( out.distance, 0.05f, 100000.0f );
	out.scale = graphics::focusing_scale ( eye.field_y, stock::clamp ( eye.photo.aperture, 0.5f, 64.0f ), out.distance ) * stock::clamp ( from.blur, 0.0f, 100.0f );
	out.most = stock::clamp ( from.most, 0.0f, 0.1f );
	out.blades = from.blades < 3 ? 0 : stock::min ( from.blades, 16 );
	out.samples = static_cast < int32_t > ( stock::min ( from.lens_samples, static_cast < uint32_t > ( LENSING_MOST ) ) );

}

void play::drawing_movers_gather ( world::world& in, const drawing_eye& eye, double over, double step, stock::list < graphics::streak_mover >& out ) {

	const int32_t kinds [ 2 ] = { in.types.mesh_3d, in.types.model_3d };

	if ( step <= 0.0 )
		return;

	double back = over / step;

	for ( int32_t kind : kinds ) {

		world::query_walk walk;
		world::query_chunk chunk;

		while ( kind >= 0 && world::query_each ( in, kind, walk, chunk ) ) {

			const world::table& rows = in.tables [ chunk.table_index ];
			bool held = world::table_column_of ( rows, in.types.parent ) != TABLE_NO_COLUMN;
			bool twice = kind == in.types.mesh_3d && world::table_column_of ( rows, in.types.model_3d ) != TABLE_NO_COLUMN;

			bool handed = handing_apart ( in, rows );
			bool posed = in.types.skeleton_3d >= 0 && world::table_column_of ( rows, in.types.skeleton_3d ) != TABLE_NO_COLUMN;

			if ( twice || ( !held && !posed && !handed && !world::transforms_touched ( in, rows, rows.chunks [ chunk.chunk ], in.last->tick ) ) )
				continue;

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				world::entity one = chunk.ids [ r ];
				int32_t at = static_cast < int32_t > ( one.index );
				lathe::model_3d model;
				graphics::streak_mover mover;

				if ( at >= in.last->before.count ( ) || in.last->before [ at ].generation != one.generation || world::smoothing_is_exact ( in, *in.last, one ) || !world::world_shown ( in, one ) )
					continue;

				const world::placed_transform& then = in.last->before [ at ].placed;
				world::placed_transform now = world::transforms_world ( in, one );

				bool bent = posed && characters_pose_moved ( in, one, static_cast < float > ( back ), mover.pose, mover.pose_before );

				if ( !bent && !handed && stock::bytes_equal ( &then, &now, sizeof ( now ) ) )
					continue;

				world::placed_transform shown = drawing_place ( in, one );
				world::placed_transform before = shown;

				before.position = shown.position - ( now.position - then.position ) * back;
				before.rotation = stock::slerp ( shown.rotation, stock::normalize ( then.rotation * stock::conjugate ( now.rotation ) * shown.rotation ), static_cast < float > ( back ) );
				before.scale = shown.scale - ( now.scale - then.scale ) * static_cast < float > ( back );

				if ( world::cells_read ( in, one, in.types.model_3d, model ) )
					mover.file = stock::name ( world::cells_text ( in, model.path ) );

				if ( handed && !handing_seen ( in, one, eye.seer ) )
					continue;

				drawing_mover_place ( shown, eye.place, mover.model );
				drawing_mover_place ( before, eye.place, mover.before );

				if ( handed )
					handing_mover ( in, one, eye, back, mover );

				out.push ( mover );

			}

		}

	}

}

void play::drawing_mover_place ( const world::placed_transform& placed, const stock::vector3d& origin, float* out ) {

	stock::transform shaped;

	shaped.position = { static_cast < float > ( placed.position.x - origin.x ), static_cast < float > ( placed.position.y - origin.y ), static_cast < float > ( placed.position.z - origin.z ) };
	shaped.rotation = placed.rotation;
	shaped.scale = placed.scale;

	stock::matrix4 model = stock::transform_matrix ( shaped );

	stock::bytes_copy ( out, &model, 64 );

}

void play::drawing_fog_read ( world::world& in, graphics::fog_state& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = ~0ull;

	out = graphics::fog_state ( );

	while ( in.types.fog_3d >= 0 && world::query_each ( in, in.types.fog_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			lathe::fog_3d fog;

			if ( key >= best )
				continue;

			world::cells_read ( in, one, in.types.fog_3d, fog );
			drawing_sky_color ( fog.color, 1.0f, out.color );
			out.height = drawing_place ( in, one ).position.y;
			out.density = stock::clamp ( fog.density, 0.0f, 10.0f );
			out.thinning = fog.halves > 0.0f ? stock::ln_two_float / stock::max ( fog.halves, 0.01f ) : 0.0f;
			out.start = stock::max ( fog.start, 0.0f );
			out.most = stock::clamp ( fog.most, 0.0f, 1.0f );
			out.sun = stock::clamp ( fog.sun, 0.0f, 10.0f );
			out.focus = stock::clamp ( fog.focus, 1.0f, 1000.0f );
			out.haze = stock::clamp ( fog.haze, 0.0f, 1.0f );
			out.haze_spread = stock::clamp ( fog.haze_spread, 0.05f, 0.95f );
			best = key;

		}

	}

}
world::entity play::drawing_sky_read ( world::world& in, float shown, graphics::mesh_light& out ) {

	world::entity found;

	out.sky = false;

	if ( in.types.sky_3d < 0 )
		return found;

	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = 0;

	while ( world::query_each ( in, in.types.sky_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			lathe::sky_3d sky;

			if ( out.sky && key >= best )
				continue;

			world::cells_read ( in, one, in.types.sky_3d, sky );

			float bright = stock::clamp ( sky.nits ? sky.intensity * shown : sky.intensity, 0.0f, 64.0f );

			drawing_sky_color ( sky.top, bright, out.sky_top );
			drawing_sky_color ( sky.horizon, bright, out.sky_horizon );
			drawing_sky_color ( sky.ground, bright, out.sky_ground );
			out.sun_size = stock::clamp ( sky.sun_size, 0.0f, 20.0f );
			out.sky_light = stock::clamp ( sky.light, 0.0f, 4.0f );
			out.sky_turn = sky.turn == sky.turn ? sky.turn : 0.0f;
			out.sky_intensity = bright;
			out.sky_picture = stock::name ( world::cells_text ( in, sky.picture ) );
			out.sky = true;
			best = key;
			found = one;

		}

	}

	return found;

}

void play::drawing_sky_color ( const lathe::vector4& shown, float bright, float* out ) {

	out [ 0 ] = gpu::format_srgb_decode ( stock::max ( shown.x, 0.0f ) ) * bright;
	out [ 1 ] = gpu::format_srgb_decode ( stock::max ( shown.y, 0.0f ) ) * bright;
	out [ 2 ] = gpu::format_srgb_decode ( stock::max ( shown.z, 0.0f ) ) * bright;

}

bool play::drawing_lamp_before ( const graphics::mesh_lamp& one, const graphics::mesh_lamp& other ) {

	return one.weight < other.weight || ( one.weight == other.weight && one.key < other.key );

}

uint32_t play::drawing_layers ( const world::world& in, world::entity one ) {

	lathe::lit_3d lit;

	world::cells_read ( in, one, in.types.lit_3d, lit );

	return lit.layers;

}

int32_t play::drawing_order ( const world::world& in, world::entity one ) {

	lathe::order_3d made;

	world::cells_read ( in, one, in.types.order_3d, made );

	return made.order;

}

void play::drawing_lamps_order ( stock::list < graphics::mesh_lamp >& lamps ) {

	int32_t count = lamps.count ( );

	for ( int32_t step = count / 2 + count - 1; step > 0; step-- ) {

		int32_t left = stock::min ( step, count );
		int32_t at = step > count ? step - count : 0;

		if ( step < count )
			stock::swap ( lamps [ 0 ], lamps [ step ] );

		while ( at * 2 + 1 < left ) {

			int32_t below = at * 2 + 1;

			if ( below + 1 < left && drawing_lamp_before ( lamps [ below ], lamps [ below + 1 ] ) )
				below++;

			if ( !drawing_lamp_before ( lamps [ at ], lamps [ below ] ) )
				break;

			stock::swap ( lamps [ at ], lamps [ below ] );
			at = below;

		}

	}

}