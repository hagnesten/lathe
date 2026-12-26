#include "workshop/scattering/scattering.h"
#include "workshop/browsing/browsing.h"
#include "workshop/errands/errands.h"
#include "workshop/landscaping/landscaping.h"
#include "workshop/paving/paving.h"
#include "workshop/placing/placing.h"
#include "workshop/rigging/rigging.h"
#include "workshop/tracks/tracks.h"
#include "code/errands/errands.h"
#include "play/drawing/drawing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"

void workshop::scattering_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "scatter_make",
			.title = "Create scatter",
			.description = "Makes an area over which models or patterns are placed by rules: how far apart, on which slopes, heights and layers of the terrain, and how far from paths. It is selected and is one step.",
			.menu = "Entity/World/Scatter",
			.keywords = "foliage trees rocks forest procedural pcg place random spawn vegetation density rules",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = scattering_make,
			.arguments = {
				{ .name = "file", .tip = "The first model or pattern to place; more go into files in the Inspector" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" }
			}
		}
	};

	actions_rows ( registry, rows );

	const char* parts [ ] = { "scatter_3d", "position" };
	lathe::errand_info builder;

	builder.name = "build_scatter";
	builder.title = "Scatter";
	builder.parts = parts;
	builder.part_count = 2;
	builder.build = scattering_build;
	code::errands_add ( builder, &code::errands_now );

}

float workshop::scattering_chance ( uint32_t seed, uint32_t which, uint32_t what ) {

	const uint32_t from [ 3 ] = { seed, which, what };

	return static_cast < float > ( stock::hash_bytes ( from, sizeof ( from ) ) >> 40 ) / 16777216.0f;

}

void workshop::scattering_look ( action_context& at, const lathe::scatter_3d& rule, scatter_ground& out ) {

	const world::world& in = *at.doc->in;
	uint32_t scene = journal_span ( *at.doc );

	grounding_plots ( in, scene, out.plots );

	for ( int32_t i = 0; rule.layer != lathe::SCATTER_ANYWHERE && i < out.plots.count ( ); i++ ) {

		scatter_plot made;
		stock::text path;
		stock::text before;
		stock::text why;

		made.plot = i;

		if ( landscaping_paint_find ( in, out.plots [ i ].one, browsing_root ( *at.game ), path, why ) && landscaping_paint_load ( path, before, made.paint, why ) )
			out.paints.push ( stock::move ( made ) );

	}

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		lathe::path_3d path;
		scatter_path made;
		track_line line;

		if ( !one.valid ( ) || in.types.path_3d < 0 || !world::world_has ( in, one, in.types.path_3d ) || !world::scene_within ( in, one, scene ) || !paving_read ( in, one, path ) )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );
		bool wide = path.kind == lathe::PATH_ROAD || path.kind == lathe::PATH_RIVER;

		tracks_line ( path, line );
		made.reach = wide ? path.width * 0.5f : 0.0f;

		for ( const stock::vector3& point : line.points ) {

			stock::vector3d spot = grounding_out ( placed, point );

			if ( made.spots.empty ( ) )
				made.low = made.high = spot;

			made.low = { stock::min ( made.low.x, spot.x ), 0.0, stock::min ( made.low.z, spot.z ) };
			made.high = { stock::max ( made.high.x, spot.x ), 0.0, stock::max ( made.high.z, spot.z ) };
			made.spots.push ( spot );

		}

		out.paths.push ( stock::move ( made ) );

	}

}

uint32_t workshop::scattering_layer ( const scatter_ground& ground, double x, double z ) {

	for ( const scatter_plot& one : ground.paints ) {

		const ground_plot& plot = ground.plots [ one.plot ];
		stock::vector3 spot = stock::rotate ( stock::conjugate ( plot.placed.rotation ), stock::relative ( { x, plot.placed.position.y, z }, plot.placed.position ) );
		float across = spot.x / plot.size.x + 0.5f;
		float down = spot.z / plot.size.z + 0.5f;

		if ( across < 0.0f || across > 1.0f || down < 0.0f || down > 1.0f || one.paint.width < 1 || one.paint.height < 1 )
			continue;

		int32_t column = static_cast < int32_t > ( across * static_cast < float > ( one.paint.width - 1 ) + 0.5f );
		int32_t row = static_cast < int32_t > ( down * static_cast < float > ( one.paint.height - 1 ) + 0.5f );
		const float* shares = one.paint.shares.data ( ) + ( row * one.paint.width + column ) * SCULPTING_LAYERS;
		float left = 1.0f;
		float best = 0.0f;
		uint32_t found = lathe::SCATTER_LOWEST;

		for ( int32_t layer = SCULPTING_LAYERS - 1; layer >= 0; layer-- ) {

			float share = shares [ layer ] * left;

			if ( share > best ) {

				best = share;
				found = lathe::SCATTER_LAYER_1 + static_cast < uint32_t > ( layer );

			}

			left -= share;

		}

		return left >= best ? static_cast < uint32_t > ( lathe::SCATTER_LOWEST ) : found;

	}

	return lathe::SCATTER_ANYWHERE;

}

bool workshop::scattering_clear ( const scatter_ground& ground, double x, double z, float clear ) {

	for ( const scatter_path& path : ground.paths ) {

		double reach = static_cast < double > ( path.reach + clear );

		if ( path.spots.empty ( ) || x < path.low.x - reach || x > path.high.x + reach || z < path.low.z - reach || z > path.high.z + reach )
			continue;

		for ( int32_t i = 0; i + 1 < path.spots.count ( ); i++ ) {

			double way_x = path.spots [ i + 1 ].x - path.spots [ i ].x;
			double way_z = path.spots [ i + 1 ].z - path.spots [ i ].z;
			double from_x = x - path.spots [ i ].x;
			double from_z = z - path.spots [ i ].z;
			double square = way_x * way_x + way_z * way_z;
			double share = square > 0.0 ? stock::clamp ( ( from_x * way_x + from_z * way_z ) / square, 0.0, 1.0 ) : 0.0;
			double gap_x = from_x - way_x * share;
			double gap_z = from_z - way_z * share;

			if ( gap_x * gap_x + gap_z * gap_z < reach * reach )
				return false;

		}

	}

	return true;

}

bool workshop::scattering_spots ( const lathe::scatter_3d& rule, const float* shares, const world::placed_transform& placed, const scatter_ground& ground, int32_t most, stock::list < scatter_spot >& out, stock::text& why ) {

	float apart = stock::max ( rule.apart, SCATTERING_LEAST );
	float wide = stock::max ( rule.area.x, 0.0f );
	float deep = stock::max ( rule.area.y, 0.0f );
	float cell = apart / stock::sqrt ( 2.0f );
	double cells = ( static_cast < double > ( wide / cell ) + 1.0 ) * ( static_cast < double > ( deep / cell ) + 1.0 );
	float all = 0.0f;
	stock::list < int32_t > taken;

	if ( cells > static_cast < double > ( SCATTERING_CELLS_MOST ) ) {

		why = stock::text ( "the area is too large for things so close together; make apart larger or area smaller" );

		return false;

	}

	int32_t columns = static_cast < int32_t > ( wide / cell ) + 1;
	int32_t rows = static_cast < int32_t > ( deep / cell ) + 1;

	taken.fill ( columns * rows, -1 );

	stock::list < stock::vector2 > flat;

	for ( int32_t i = 0; i < LATHE_SCATTER_FILES; i++ )
		all += shares [ i ];

	if ( all <= 0.0f )
		return true;

	for ( int32_t i = 0; i < most * SCATTERING_TRIES && out.count ( ) < most; i++ ) {

		uint32_t which = static_cast < uint32_t > ( i );
		stock::vector2 spot = { scattering_chance ( rule.seed, which, 0 ) * wide, scattering_chance ( rule.seed, which, 1 ) * deep };
		int32_t column = stock::min ( static_cast < int32_t > ( spot.x / cell ), columns - 1 );
		int32_t row = stock::min ( static_cast < int32_t > ( spot.y / cell ), rows - 1 );
		float x = spot.x - wide * 0.5f;
		float z = spot.y - deep * 0.5f;
		bool free = true;

		if ( rule.round && ( x * x * deep * deep + z * z * wide * wide ) * 4.0f > wide * wide * deep * deep )
			continue;

		for ( int32_t r = stock::max ( row - 2, 0 ); free && r <= stock::min ( row + 2, rows - 1 ); r++ )
			for ( int32_t c = stock::max ( column - 2, 0 ); free && c <= stock::min ( column + 2, columns - 1 ); c++ ) {

				int32_t near = taken [ r * columns + c ];

				if ( near < 0 )
					continue;

				stock::vector2 gap = flat [ near ] - spot;

				free = gap.x * gap.x + gap.y * gap.y >= apart * apart;

			}

		if ( !free )
			continue;

		scatter_spot made;
		stock::vector3 turned = stock::rotate ( placed.rotation, { x, 0.0f, z } );

		made.at = { placed.position.x + static_cast < double > ( turned.x ), placed.position.y, placed.position.z + static_cast < double > ( turned.z ) };

		if ( !grounding_height ( ground.plots, made.at.x, made.at.z, made.at.y, made.normal ) && ( rule.ground || rule.layer != lathe::SCATTER_ANYWHERE ) )
			continue;

		float steep = stock::acos ( stock::clamp ( made.normal.y, -1.0f, 1.0f ) ) / stock::radians_per_degree_float;

		if ( steep < rule.slope.x || steep > rule.slope.y || made.at.y < static_cast < double > ( rule.heights.x ) || made.at.y > static_cast < double > ( rule.heights.y ) )
			continue;

		if ( rule.layer != lathe::SCATTER_ANYWHERE && scattering_layer ( ground, made.at.x, made.at.z ) != rule.layer )
			continue;

		if ( !scattering_clear ( ground, made.at.x, made.at.z, rule.clear ) )
			continue;

		float pick = scattering_chance ( rule.seed, which, 2 ) * all;

		for ( int32_t f = 0; f < LATHE_SCATTER_FILES; f++ ) {

			if ( shares [ f ] <= 0.0f )
				continue;

			made.file = f;

			if ( pick < shares [ f ] )
				break;

			pick -= shares [ f ];

		}

		made.turn = ( scattering_chance ( rule.seed, which, 3 ) - 0.5f ) * rule.turn * stock::radians_per_degree_float;
		made.size = stock::lerp ( rule.size.x, rule.size.y, scattering_chance ( rule.seed, which, 4 ) );
		made.which = which;
		taken [ row * columns + column ] = out.count ( );
		flat.push ( spot );
		out.push ( made );

	}

	return true;

}

void workshop::scattering_build ( lathe::desk& at, const void* const* parts ) {

	action_context& own = *static_cast < errand_visit* > ( at.self )->at;
	document& doc = *own.doc;
	const world::world& in = *doc.in;
	const lathe::scatter_3d& rule = *static_cast < const lathe::scatter_3d* > ( parts [ 0 ] );
	world::placed_transform placed = play::drawing_place ( in, journal_entity ( doc, at.owner ( ) ) );
	stock::text files [ LATHE_SCATTER_FILES ];
	float shares [ LATHE_SCATTER_FILES ] = { };
	stock::list < scatter_spot > spots;
	scatter_ground ground;
	stock::text why;
	int32_t most = static_cast < int32_t > ( stock::min < uint32_t > ( rule.most, SCATTERING_MOST ) );
	bool any = false;

	for ( int32_t i = 0; i < LATHE_SCATTER_FILES; i++ ) {

		files [ i ] = stock::text ( world::cells_text ( in, rule.files [ i ] ) );
		shares [ i ] = files [ i ].empty ( ) ? 0.0f : stock::max ( rule.shares [ i ], 0.0f );
		any = any || shares [ i ] > 0.0f;

		if ( shares [ i ] > 0.0f && ( files [ i ].ends ( ".pattern" ) || files [ i ].ends ( ".scene" ) ) )
			most = stock::min ( most, SCATTERING_PATTERNS_MOST );

	}

	if ( !any || most < 1 )
		return;

	scattering_look ( own, rule, ground );

	if ( !scattering_spots ( rule, shares, placed, ground, most, spots, why ) ) {

		at.refuse ( "{}", why.get ( ) );

		return;

	}

	for ( const scatter_spot& spot : spots ) {

		stock::vector3 up = stock::normalize ( stock::lerp ( stock::vector3 { 0.0f, 1.0f, 0.0f }, spot.normal, stock::saturate ( rule.lean ) ) );
		stock::quaternion turn = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, up ) * stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, spot.turn );
		stock::quaternion back = stock::conjugate ( placed.rotation );
		stock::vector3d where = { spot.at.x - static_cast < double > ( up.x * rule.sink ), spot.at.y - static_cast < double > ( up.y * rule.sink ), spot.at.z - static_cast < double > ( up.z * rule.sink ) };
		track_step step;
		uint64_t made = 0;

		step.side = stock::rotate ( back, stock::rotate ( turn, { 0.0f, 0.0f, 1.0f } ) );
		step.up = stock::rotate ( back, up );

		stock::text size = stock::writer ( ).real ( spot.size ).letter ( ' ' ).real ( spot.size ).letter ( ' ' ).real ( spot.size ).take ( );

		if ( !paving_piece ( own, files [ spot.file ].get ( ), nullptr, rule.solid, step, grounding_into ( placed, where ), made, why ) || !journal_set ( doc, made, "scale.value", size.get ( ) ) ) {

			at.refuse ( "{}", why.empty ( ) ? doc.problem.get ( ) : why.get ( ) );

			return;

		}

		static_cast < errand_visit* > ( at.self )->keyed.push ( made );
		static_cast < errand_visit* > ( at.self )->keys.push ( spot.which * SCATTERING_KEYS + 1u );

	}

}

bool workshop::scattering_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	stock::text file ( given.get ( "file" ) );
	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"Scatter\"" ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) && journal_add ( doc, id, "scatter_3d" );

	if ( fine && !file.empty ( ) )
		fine = journal_set ( doc, id, "scatter_3d.files.0", actions_quoted ( file.get ( ) ).get ( ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( file.empty ( ) ? "name models or patterns in files" : "seed places them another way" );

	return true;

}