#include "workshop/paving/paving.h"
#include "workshop/browsing/browsing.h"
#include "workshop/errands/errands.h"
#include "workshop/landscaping/landscaping.h"
#include "workshop/placing/placing.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/shelf/shelf.h"
#include "code/errands/errands.h"
#include "models/glb/glb.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/sculpting/sculpting.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"

void workshop::paving_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const action_row rows [ ] = {
		{
			.name = "path_make",
			.title = "Create path",
			.description = "Makes a line through points with a road, a river, a fence or a bent model along it. Its points are dragged in the 3D scene view, and what is built follows. It is selected and is one step.",
			.menu = "Entity/World/Path",
			.keywords = "spline curve road river fence wall rail pipe cable bezier track water",
			.needs = editing | ACTION_NEEDS_PROJECT,
			.run = paving_make,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What is built along it", .fallback = "road", .choices = "line road river pieces bent" },
				{ .name = "file", .tip = "The model or pattern of a piece, or the model that is bent" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long it is to begin with, in units", .fallback = "20", .least = 0.1 }
			}
		},
		{
			.name = "path_point",
			.title = "Edit path point",
			.description = "Moves, adds or removes one point of a path. It is one step.",
			.keywords = "spline curve road river fence vertex insert delete move",
			.needs = editing,
			.run = paving_point,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the path_3d, as @id", .required = true },
				{ .name = "index", .kind = argument_kind::WHOLE, .tip = "Which point, from 0; none for one past the last" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where along x, in the entity's frame; none keeps a moved point's and puts a new one between its neighbors" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in the entity's frame; none as for x" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where along z, in the entity's frame; none as for x" },
				{ .name = "edit", .kind = argument_kind::CHOICE, .tip = "move puts the point there, insert adds one before it, remove takes it out", .fallback = "move", .choices = "move insert remove" }
			}
		},
		{
			.name = "path_press",
			.title = "Shape ground to path",
			.description = "Brings the terrain to the height of a path, so that a road lies in it without bumps, or digs the bed of a river. The path's points take the height of the ground first and then keep it. It is one step.",
			.menu = "Entity/World/Shape ground to path",
			.keywords = "spline road river terrain dig flatten bed carve heights",
			.needs = editing | ACTION_NEEDS_PROJECT,
			.run = paving_press,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the path_3d, as @id", .required = true },
				{ .name = "edge", .kind = argument_kind::NUMBER, .tip = "How far beside the path the ground slopes back to what it was, in meters", .fallback = "4", .least = 0.0 },
				{ .name = "depth", .kind = argument_kind::NUMBER, .tip = "How deep the middle is dug below the path, in meters; none for 1.5 under a river and 0 under the rest" }
			}
		}
	};

	actions_rows ( registry, rows );

	const char* parts [ ] = { "path_3d", "position" };
	lathe::errand_info builder;

	builder.name = "build_path";
	builder.title = "Path";
	builder.parts = parts;
	builder.part_count = 2;
	builder.build = paving_build;
	code::errands_add ( builder, &code::errands_now );

}

bool workshop::paving_read ( const world::world& in, world::entity one, lathe::path_3d& out ) {

	if ( !one.valid ( ) || in.types.path_3d < 0 || !world::cells_read ( in, one, in.types.path_3d, out ) )
		return false;

	out.count = stock::clamp < uint32_t > ( out.count, PAVING_LEAST, LATHE_PATH_POINTS );

	return true;

}

bool workshop::paving_write ( document& doc, uint64_t id, const lathe::path_3d& path ) {

	stock::writer points;
	stock::writer count;

	for ( const lathe::vector3& point : path.points )
		points.real ( static_cast < double > ( point.x ) ).letter ( ' ' ).real ( static_cast < double > ( point.y ) ).letter ( ' ' ).real ( static_cast < double > ( point.z ) ).letter ( ' ' );

	count.natural ( path.count );

	return journal_set ( doc, id, "path_3d.points", points.get ( ) ) && journal_set ( doc, id, "path_3d.count", count.get ( ) );

}

void workshop::paving_look ( document& doc, world::entity one, paving_ground& out ) {

	grounding_plots ( *doc.in, journal_span ( doc ), out.plots );
	out.placed = play::drawing_place ( *doc.in, one );

}

bool workshop::paving_height ( void* self, stock::vector3& point, float lift ) {

	const paving_ground& ground = *static_cast < const paving_ground* > ( self );
	stock::vector3d spot = grounding_out ( ground.placed, point );
	stock::vector3 normal;
	double height = 0.0;

	if ( !grounding_height ( ground.plots, spot.x, spot.z, height, normal ) )
		return false;

	spot.y = height + static_cast < double > ( lift );
	point = grounding_into ( ground.placed, spot );

	return true;

}

bool workshop::paving_store ( const stock::text& path, const stock::text& text, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );

	if ( !text.empty ( ) )
		os::folder_create ( stock::path_parent ( full ) );

	os::file_error error = text.empty ( ) ? os::file_remove ( full ) : os::file_replace ( full, text.get ( ), text.size ( ) );

	if ( error != os::file_error::NONE ) {

		why = stock::writer ( ).add ( text.empty ( ) ? "cannot remove " : "cannot write " ).add ( full ).take ( );

		return false;

	}

	animation::shelf_forget ( path.get ( ) );

	return true;

}

uint64_t workshop::paving_model ( action_context& at, uint64_t owner, const char* stem, const char* title, const models::model& from, const char* material, bool solid, stock::text& why ) {

	document& doc = *at.doc;
	stock::text path = stock::writer ( ).add ( PAVING_FOLDER ).add ( stem ).letter ( '-' ).natural ( owner ).add ( ".glb" ).take ( );
	stock::list < uint8_t > old;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > beside;

	if ( !models::glb_write ( from, nullptr, whole, beside, why ) )
		return 0;

	os::file_load ( animation::shelf_full ( path.get ( ) ), old );

	stock::text before ( reinterpret_cast < const char* > ( old.data ( ) ), old.count ( ) );
	stock::text after ( reinterpret_cast < const char* > ( whole.data ( ) ), whole.count ( ) );

	if ( before != after && !journal_file ( doc, path.get ( ), before, after, paving_store, title ) ) {

		why = doc.problem;

		return 0;

	}

	uint64_t id = journal_create ( doc );
	bool fine = id != 0;

	auto set = [ & ] ( const char* name, const char* value ) {

		fine = fine && journal_set ( doc, id, name, value );

	};

	set ( "name.value", actions_quoted ( title ).get ( ) );
	set ( "position.value", "0 0 0" );
	set ( "model_3d.path", actions_quoted ( path.get ( ) ).get ( ) );

	if ( material && material [ 0 ] )
		set ( "material_3d.file", actions_quoted ( material ).get ( ) );

	if ( solid )
		set ( "collider_3d.shape", "5" );

	fine = fine && journal_add ( doc, id, "still" );

	if ( !fine )
		why = doc.problem;

	return fine ? id : 0;

}

bool workshop::paving_piece ( action_context& at, const char* file, const char* material, bool solid, const track_step& step, stock::vector3 spot, uint64_t& made, stock::text& why ) {

	document& doc = *at.doc;
	stock::text path ( file );
	stock::quaternion turn = stock::look_rotation ( -step.side, step.up );
	bool fine = true;

	if ( path.ends ( ".pattern" ) || path.ends ( ".scene" ) ) {

		action_result placed = actions_command ( *at.registry, at, stock::writer ( ).add ( "pattern_place path=" ).add ( actions_quoted ( file ) ).get ( ) );

		made = placed.fine ? actions_id ( placed.value.get ( ) ) : 0;

		if ( !made ) {

			why = placed.message;

			return false;

		}

	} else {

		made = journal_create ( doc );
		fine = made != 0 && journal_set ( doc, made, "name.value", actions_quoted ( stock::path_stem ( path ).get ( ) ).get ( ) ) && journal_set ( doc, made, "model_3d.path", actions_quoted ( file ).get ( ) );

		if ( fine && material && material [ 0 ] )
			fine = journal_set ( doc, made, "material_3d.file", actions_quoted ( material ).get ( ) );

		if ( fine && solid )
			fine = journal_set ( doc, made, "collider_3d.shape", "5" );

		fine = fine && journal_add ( doc, made, "still" );

	}

	fine = fine && journal_set ( doc, made, "position.value", stock::writer ( ).real ( spot.x ).letter ( ' ' ).real ( spot.y ).letter ( ' ' ).real ( spot.z ).get ( ) );
	fine = fine && journal_set ( doc, made, "rotation.value", stock::writer ( ).real ( turn.x ).letter ( ' ' ).real ( turn.y ).letter ( ' ' ).real ( turn.z ).letter ( ' ' ).real ( turn.w ).get ( ) );

	if ( !fine )
		why = doc.problem;

	return fine;

}

bool workshop::paving_pieces ( action_context& at, const lathe::path_3d& path, const stock::text* files, const track_line& line, paving_ground& ground, stock::text& why ) {

	int32_t count = tracks_count ( line.length, stock::max ( path.spacing, 0.05f ) );
	bool heavy = files [ 0 ].ends ( ".pattern" ) || files [ 0 ].ends ( ".scene" ) || files [ 1 ].ends ( ".pattern" ) || files [ 1 ].ends ( ".scene" );
	int32_t most = heavy ? PAVING_PATTERNS_MOST : PAVING_PIECES_MOST;
	float share = count > 0 ? line.length / static_cast < float > ( count ) : 0.0f;

	if ( count > most ) {

		why = stock::writer ( ).add ( "it would take " ).number ( count ).add ( " pieces and at most " ).number ( most ).add ( " are placed; make spacing larger" ).take ( );

		return false;

	}

	auto rest = [ & ] ( track_step& step ) {

		if ( !path.ground || !paving_height ( &ground, step.at, path.lift ) )
			step.at.y += path.lift;

	};

	for ( int32_t i = 0; i < count; i++ ) {

		track_step from = tracks_at ( line, share * static_cast < float > ( i ), path.upright );
		track_step to = tracks_at ( line, share * static_cast < float > ( i + 1 ), path.upright );
		track_step step = tracks_at ( line, share * ( static_cast < float > ( i ) + 0.5f ), path.upright );
		uint64_t made = 0;

		rest ( from );
		rest ( to );
		step.at = ( from.at + to.at ) * 0.5f;

		stock::vector3 along = to.at - from.at;

		if ( path.upright )
			along.y = 0.0f;

		if ( stock::length_squared ( along ) > 1.0e-8f ) {

			stock::vector3 side = stock::cross ( along, { 0.0f, 1.0f, 0.0f } );

			step.along = stock::normalize ( along );
			step.side = stock::length_squared ( side ) > 1.0e-10f ? stock::normalize ( side ) : step.side;
			step.up = stock::normalize ( stock::cross ( step.side, step.along ) );

		}

		if ( !files [ 0 ].empty ( ) ) {

			if ( !paving_piece ( at, files [ 0 ].get ( ), files [ 2 ].get ( ), path.solid, step, step.at, made, why ) )
				return false;

			continue;

		}

		if ( !files [ 1 ].empty ( ) )
			continue;

		document& doc = *at.doc;
		float tall = stock::max ( path.thick, 0.01f );
		stock::vector3 middle = step.at + step.up * ( tall * 0.5f );
		stock::quaternion turn = stock::look_rotation ( -step.side, step.up );

		made = journal_create ( doc );

		bool fine = made != 0 && journal_set ( doc, made, "name.value", "\"Board\"" ) && journal_set ( doc, made, "mesh_3d.shape", "0" );

		fine = fine && journal_set ( doc, made, "position.value", stock::writer ( ).real ( middle.x ).letter ( ' ' ).real ( middle.y ).letter ( ' ' ).real ( middle.z ).get ( ) );
		fine = fine && journal_set ( doc, made, "rotation.value", stock::writer ( ).real ( turn.x ).letter ( ' ' ).real ( turn.y ).letter ( ' ' ).real ( turn.z ).letter ( ' ' ).real ( turn.w ).get ( ) );
		fine = fine && journal_set ( doc, made, "scale.value", stock::writer ( ).real ( stock::length ( to.at - from.at ) ).letter ( ' ' ).real ( tall ).letter ( ' ' ).real ( stock::min ( tall, 0.1f ) ).get ( ) );

		if ( fine && !files [ 2 ].empty ( ) )
			fine = journal_set ( doc, made, "material_3d.file", actions_quoted ( files [ 2 ].get ( ) ).get ( ) );

		if ( fine && path.solid )
			fine = journal_add ( doc, made, "collider_3d" );

		if ( !fine || !journal_add ( doc, made, "still" ) ) {

			why = doc.problem;

			return false;

		}

	}

	for ( int32_t i = 0; !files [ 1 ].empty ( ) && i < count + ( line.closed ? 0 : 1 ); i++ ) {

		track_step step = tracks_at ( line, share * static_cast < float > ( i ), true );
		uint64_t made = 0;

		rest ( step );

		if ( !paving_piece ( at, files [ 1 ].get ( ), files [ 2 ].get ( ), path.solid, step, step.at, made, why ) )
			return false;

	}

	return true;

}

void workshop::paving_build ( lathe::desk& at, const void* const* parts ) {

	action_context& own = *static_cast < errand_visit* > ( at.self )->at;
	document& doc = *own.doc;
	const world::world& in = *doc.in;
	lathe::path_3d path = *static_cast < const lathe::path_3d* > ( parts [ 0 ] );
	const stock::text files [ 3 ] = { stock::text ( world::cells_text ( in, path.file ) ), stock::text ( world::cells_text ( in, path.post ) ), stock::text ( world::cells_text ( in, path.material ) ) };
	uint64_t owner = at.owner ( );
	paving_ground ground;
	track_line line;
	models::model made;
	stock::text why;
	bool fine = true;

	path.count = stock::clamp < uint32_t > ( path.count, PAVING_LEAST, LATHE_PATH_POINTS );
	tracks_line ( path, line );

	if ( path.kind == lathe::PATH_LINE || line.length < 0.01f )
		return;

	paving_look ( doc, journal_entity ( doc, owner ), ground );

	track_rise rise = { &ground, paving_height };

	if ( path.kind == lathe::PATH_PIECES ) {

		fine = paving_pieces ( own, path, files, line, ground, why );

	} else if ( path.kind == lathe::PATH_BENT ) {

		models::model from;

		if ( files [ 0 ].empty ( ) )
			return;

		fine = models::model_load ( animation::shelf_full ( files [ 0 ].get ( ) ), from, why ) && tracks_bend ( line, path, rise, from, made, why );
		fine = fine && paving_model ( own, owner, "bent", stock::path_stem ( files [ 0 ] ).get ( ), made, files [ 2 ].get ( ), path.solid, why ) != 0;

	} else {

		bool water = path.kind == lathe::PATH_RIVER;

		tracks_strip ( line, path, rise, made );
		fine = paving_model ( own, owner, "path", water ? "River" : "Road", made, files [ 2 ].get ( ), path.solid && !water, why ) != 0;

	}

	if ( !fine )
		at.refuse ( "{}", why.get ( ) );

}

bool workshop::paving_make ( action_context& at, const action_values& given, action_result& out ) {

	const char* names [ 5 ] = { "line", "road", "river", "pieces", "bent" };
	const char* titles [ 5 ] = { "Path", "Road", "River", "Fence", "Bent model" };
	document& doc = *at.doc;
	stock::text file ( given.get ( "file" ) );
	float reach = static_cast < float > ( rigging_number ( given, "length", 20.0 ) ) * 0.5f;
	lathe::path_3d path;
	int32_t kind = 1;

	for ( int32_t i = 0; i < 5; i++ )
		if ( stock::equal ( given.get ( "kind" ), names [ i ] ) )
			kind = i;

	if ( kind == static_cast < int32_t > ( lathe::PATH_BENT ) && file.empty ( ) ) {

		out.message = stock::text ( "a bent path needs the file of a model" );

		return false;

	}

	path.points [ 0 ] = { -reach, 0.0f, 0.0f };
	path.points [ 1 ] = { 0.0f, 0.0f, 0.0f };
	path.points [ 2 ] = { reach, 0.0f, 0.0f };
	path.count = 3;

	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", actions_quoted ( titles [ kind ] ).get ( ) ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) );

	fine = fine && journal_set ( doc, id, "path_3d.kind", stock::writer ( ).number ( kind ).get ( ) ) && paving_write ( doc, id, path );

	if ( fine && !file.empty ( ) )
		fine = journal_set ( doc, id, "path_3d.file", actions_quoted ( file.get ( ) ).get ( ) );

	if ( fine && kind == static_cast < int32_t > ( lathe::PATH_PIECES ) && file.empty ( ) )
		fine = journal_set ( doc, id, "path_3d.thick", "1" );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "drag its points in the 3D scene view" );

	return true;

}

void workshop::paving_insert ( lathe::path_3d& path, int32_t index, stock::vector3 point ) {

	if ( path.count >= LATHE_PATH_POINTS )
		return;

	for ( int32_t i = static_cast < int32_t > ( path.count ); i > index; i-- )
		path.points [ i ] = path.points [ i - 1 ];

	path.points [ index ] = { point.x, point.y, point.z };
	path.count++;

}

void workshop::paving_remove ( lathe::path_3d& path, int32_t index ) {

	for ( int32_t i = index; i + 1 < static_cast < int32_t > ( path.count ); i++ )
		path.points [ i ] = path.points [ i + 1 ];

	path.count--;
	path.points [ path.count ] = { };

}

bool workshop::paving_point ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	lathe::path_3d path;

	if ( !one.valid ( ) )
		return false;

	if ( !paving_read ( *at.doc->in, one, path ) ) {

		out.message = stock::text ( "the entity has no path_3d; path_make makes one" );

		return false;

	}

	bool inserts = stock::equal ( given.get ( "edit" ), "insert" );
	bool removes = stock::equal ( given.get ( "edit" ), "remove" );
	int32_t count = static_cast < int32_t > ( path.count );
	double index = rigging_number ( given, "index", static_cast < double > ( inserts ? count : count - 1 ) );

	if ( index < 0.0 || index > static_cast < double > ( inserts ? count : count - 1 ) ) {

		out.message = stock::writer ( ).add ( "the path has points 0 to " ).number ( count - 1 ).take ( );

		return false;

	}

	if ( ( inserts && count >= LATHE_PATH_POINTS ) || ( removes && count <= PAVING_LEAST ) ) {

		out.message = stock::writer ( ).add ( inserts ? "a path holds at most " : "a path needs at least " ).number ( inserts ? LATHE_PATH_POINTS : PAVING_LEAST ).add ( " points" ).take ( );

		return false;

	}

	int32_t which = static_cast < int32_t > ( index );

	if ( removes ) {

		paving_remove ( path, which );

	} else {

		if ( inserts ) {

			lathe::vector3 last = path.points [ count - 1 ];
			lathe::vector3 next = path.closed ? lathe::path_spot ( path, count - 1, 0.5f ) : last * 2.0f - path.points [ count - 2 ];
			lathe::vector3 first = path.points [ 0 ] * 2.0f - path.points [ 1 ];
			lathe::vector3 spot = which == count ? next : which == 0 ? first : lathe::path_spot ( path, which - 1, 0.5f );

			paving_insert ( path, which, { spot.x, spot.y, spot.z } );

		}

		lathe::vector3& point = path.points [ which ];

		point.x = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( point.x ) ) );
		point.y = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( point.y ) ) );
		point.z = static_cast < float > ( rigging_number ( given, "z", static_cast < double > ( point.z ) ) );

	}

	if ( !paving_write ( *at.doc, id, path ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::writer ( ).number ( which ).take ( );
	out.message = stock::writer ( ).add ( inserts ? "added point " : removes ? "removed point " : "moved point " ).number ( which ).take ( );

	return true;

}

int32_t workshop::paving_press_plot ( const ground_plot& plot, const lathe::path_3d& path, const stock::list < stock::vector3d >& line, float edge, float depth, stock::list < float >& heights, int32_t columns, int32_t rows ) {

	stock::list < stock::vector3 > spots;
	stock::list < float > nearest;
	stock::list < float > levels;
	stock::quaternion back = stock::conjugate ( plot.placed.rotation );
	float half = path.width * 0.5f;
	float reach = half + edge;
	float across = static_cast < float > ( columns - 1 ) / plot.size.x;
	float down = static_cast < float > ( rows - 1 ) / plot.size.z;
	int32_t changed = 0;

	for ( const stock::vector3d& point : line )
		spots.push ( stock::rotate ( back, stock::relative ( point, plot.placed.position ) ) );

	nearest.fill ( columns * rows, reach );
	levels.fill ( columns * rows, 0.0f );

	for ( int32_t i = 0; i + 1 < spots.count ( ); i++ ) {

		stock::vector3 a = spots [ i ];
		stock::vector3 way = spots [ i + 1 ] - a;
		float square = way.x * way.x + way.z * way.z;
		int32_t left = static_cast < int32_t > ( stock::clamp ( stock::floor ( ( stock::min ( a.x, a.x + way.x ) - reach + plot.size.x * 0.5f ) * across ), 0.0f, static_cast < float > ( columns ) ) );
		int32_t right = static_cast < int32_t > ( stock::clamp ( stock::ceil ( ( stock::max ( a.x, a.x + way.x ) + reach + plot.size.x * 0.5f ) * across ), -1.0f, static_cast < float > ( columns - 1 ) ) );
		int32_t top = static_cast < int32_t > ( stock::clamp ( stock::floor ( ( stock::min ( a.z, a.z + way.z ) - reach + plot.size.z * 0.5f ) * down ), 0.0f, static_cast < float > ( rows ) ) );
		int32_t bottom = static_cast < int32_t > ( stock::clamp ( stock::ceil ( ( stock::max ( a.z, a.z + way.z ) + reach + plot.size.z * 0.5f ) * down ), -1.0f, static_cast < float > ( rows - 1 ) ) );

		for ( int32_t z = top; z <= bottom; z++ )
			for ( int32_t x = left; x <= right; x++ ) {

				float px = static_cast < float > ( x ) / across - plot.size.x * 0.5f - a.x;
				float pz = static_cast < float > ( z ) / down - plot.size.z * 0.5f - a.z;
				float share = square > 0.0f ? stock::saturate ( ( px * way.x + pz * way.z ) / square ) : 0.0f;
				float gap_x = px - way.x * share;
				float gap_z = pz - way.z * share;
				float gap = stock::sqrt ( gap_x * gap_x + gap_z * gap_z );

				if ( gap >= nearest [ z * columns + x ] )
					continue;

				nearest [ z * columns + x ] = gap;
				levels [ z * columns + x ] = a.y + way.y * share;

			}

	}

	for ( int32_t i = 0; i < nearest.count ( ); i++ ) {

		float gap = nearest [ i ];

		if ( gap >= reach )
			continue;

		float inside = stock::saturate ( gap / stock::max ( half, 1.0e-4f ) );
		float fall = gap <= half || edge <= 0.0f ? 1.0f : 1.0f - ( gap - half ) / edge;
		float level = stock::saturate ( ( levels [ i ] - depth * ( 1.0f - inside * inside ) ) / stock::max ( plot.size.y, 1.0e-6f ) );
		float was = heights [ i ];

		heights [ i ] = stock::lerp ( was, level, fall * fall * ( 3.0f - 2.0f * fall ) );
		changed += heights [ i ] != was ? 1 : 0;

	}

	return changed;

}

bool workshop::paving_press ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	lathe::path_3d path;
	paving_ground ground;
	track_line line;
	stock::list < stock::vector3d > along;
	int32_t changed = 0;

	if ( !one.valid ( ) )
		return false;

	if ( !paving_read ( *doc.in, one, path ) ) {

		out.message = stock::text ( "the entity has no path_3d; path_make makes one" );

		return false;

	}

	paving_look ( doc, one, ground );

	if ( ground.plots.empty ( ) ) {

		out.message = stock::text ( "the scene has no terrain; terrain_make makes it" );

		return false;

	}

	float depth = static_cast < float > ( rigging_number ( given, "depth", path.kind == lathe::PATH_RIVER ? 1.5 : 0.0 ) );
	float edge = static_cast < float > ( rigging_number ( given, "edge", 4.0 ) );
	float lift = path.lift;

	for ( uint32_t i = 0; path.ground && i < path.count; i++ ) {

		stock::vector3 point = { path.points [ i ].x, path.points [ i ].y, path.points [ i ].z };

		paving_height ( &ground, point, 0.0f );
		path.points [ i ] = { point.x, point.y, point.z };

	}

	tracks_line ( path, line );

	if ( path.kind == lathe::PATH_PIECES || path.kind == lathe::PATH_BENT || path.kind == lathe::PATH_LINE )
		lift = 0.0f;

	for ( const stock::vector3& point : line.points ) {

		stock::vector3d spot = grounding_out ( ground.placed, point );

		spot.y += static_cast < double > ( stock::min ( lift, 0.0f ) );
		along.push ( spot );

	}

	for ( const ground_plot& plot : ground.plots ) {

		landscape_place place;
		play::sculpt_ground made;
		stock::text before;
		stock::text after;

		if ( !landscaping_find ( *doc.in, plot.one, place, out.message ) || !landscaping_load ( place, before, made, out.message ) )
			return false;

		int32_t moved = made.width > 1 && made.height > 1 ? paving_press_plot ( plot, path, along, edge, depth, made.heights, made.width, made.height ) : 0;

		changed += moved;

		if ( moved > 0 && ( !play::sculpting_ground_write ( made, after ) || !journal_file ( doc, place.picture.get ( ), before, after, landscaping_write, "Shape ground to path" ) ) ) {

			out.message = doc.problem;

			return false;

		}

	}

	if ( changed == 0 ) {

		out.message = stock::text ( "no terrain lies under the path, or it already has this shape" );

		return true;

	}

	if ( !paving_write ( doc, id, path ) || !journal_set ( doc, id, "path_3d.ground", "false" ) ) {

		out.message = doc.problem;

		return false;

	}

	out.value = stock::writer ( ).number ( changed ).take ( );
	out.message = stock::text ( "the ground follows the path; its points now keep their own height" );

	return true;

}