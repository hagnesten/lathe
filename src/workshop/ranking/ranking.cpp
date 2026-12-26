#include "workshop/ranking/ranking.h"
#include "workshop/placing/placing.h"
#include "play/drawing/drawing.h"
#include "play/rowing/rowing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"

void workshop::ranking_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row x = { .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" };
	const argument_row y = { .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" };
	const argument_row z = { .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" };
	const action_row rows [ ] = {
		{
			.name = "rows_make",
			.title = "Create rows of copies",
			.description = "Makes an entity that draws many copies of a model or plain shape in a line, a grid, a ring or along a path. It is selected and is one step.",
			.menu = "Entity/World/Rows of copies",
			.keywords = "cloner array repeat duplicate instances grid ring circle line motion design",
			.needs = editing,
			.run = ranking_make,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "How the copies stand", .fallback = "grid", .choices = "line grid ring path" },
				{ .name = "file", .tip = "The model to repeat; a cube when left out" },
				x,
				y,
				z
			}
		},
		{
			.name = "push_make",
			.title = "Create push on rows",
			.description = "Makes a shape that moves, turns, sizes or tints the copies of rows it reaches. Move it while the game plays and they follow. It is selected and is one step.",
			.menu = "Entity/World/Push on rows",
			.keywords = "effector falloff wave influence cloner motion design",
			.needs = editing,
			.run = ranking_push,
			.arguments = { { .name = "only", .kind = argument_kind::ENTITY, .tip = "The rows it acts on, as @id; none for every one", .fallback = "none" }, x, y, z }
		},
		{
			.name = "rows_break",
			.title = "Turn rows into entities",
			.description = "Puts an entity in place of each copy of the selected rows, or of the one given, so that each can be changed alone. Pushes do not act on them. It is one step.",
			.menu = "Entity/World/Turn rows into entities",
			.keywords = "bake unpack explode cloner instances separate",
			.needs = editing,
			.run = ranking_break,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The rows, as @id; the selected one when left out" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::ranking_made ( action_context& at, uint64_t id, bool fine, const char* said, action_result& out ) {

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( said );

	return true;

}

bool workshop::ranking_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	stock::text file ( given.get ( "file" ) );
	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"Rows\"" ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) && journal_set ( doc, id, "rows_3d.kind", given.get ( "kind" ) );

	if ( fine && !file.empty ( ) )
		fine = journal_set ( doc, id, "rows_3d.file", actions_quoted ( file.get ( ) ).get ( ) );

	return ranking_made ( at, id, fine, "push_make adds a shape that moves the copies", out );

}

bool workshop::ranking_push ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t only = actions_id ( given.get ( "only" ) );
	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"Push\"" ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) && journal_add ( doc, id, "push_3d" );

	if ( fine && only )
		fine = journal_set ( doc, id, "push_3d.only", stock::writer ( ).letter ( '@' ).natural ( only ).get ( ) );

	return ranking_made ( at, id, fine, "it lifts the copies it reaches; move, turn, grow and tint change that", out );

}

bool workshop::ranking_break ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const world::world& in = *doc.in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	stock::list < play::row_copy > copies;
	lathe::rows_3d what;
	lathe::material_3d look;

	if ( !id && !at.selection.empty ( ) )
		id = at.selection.back ( );

	world::entity one = journal_entity ( doc, id );

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.rows_3d, what ) ) {

		out.message = stock::text ( "select an entity with rows_3d" );

		return false;

	}

	stock::text file ( world::cells_text ( in, what.file ) );
	stock::text material ( world::cells_read ( in, one, in.types.material_3d, look ) ? world::cells_text ( in, look.file ) : "" );
	world::placed_transform placed = play::drawing_place ( in, one );
	stock::quaternion back = stock::conjugate ( placed.rotation );

	play::rowing_lay ( in, one, what, copies );

	if ( copies.count ( ) > RANKING_MOST || copies.empty ( ) ) {

		out.message = copies.empty ( ) ? stock::text ( "the rows have no copies" ) : stock::writer ( ).number ( copies.count ( ) ).add ( " copies are more than the " ).number ( RANKING_MOST ).add ( " that become entities at once" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < copies.count ( ); i++ ) {

		const play::row_copy& copy = copies [ i ];
		stock::vector3 spot = stock::rotate ( back, stock::relative ( copy.position, placed.position ) );
		stock::quaternion turn = back * copy.rotation;
		stock::vector3 size = copy.scale;
		uint64_t made = journal_create ( doc );

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			float whole = ( &placed.scale.x ) [ axis ];

			if ( whole == 0.0f )
				continue;

			( &spot.x ) [ axis ] /= whole;
			( &size.x ) [ axis ] /= whole;

		}

		bool fine = made != 0 && journal_move ( doc, made, id, i ) && journal_set ( doc, made, "name.value", actions_quoted ( file.empty ( ) ? "Copy" : stock::path_stem ( file ).get ( ) ).get ( ) );

		fine = fine && journal_set ( doc, made, "position.value", stock::writer ( ).real ( spot.x ).letter ( ' ' ).real ( spot.y ).letter ( ' ' ).real ( spot.z ).get ( ) );
		fine = fine && journal_set ( doc, made, "rotation.value", stock::writer ( ).real ( turn.x ).letter ( ' ' ).real ( turn.y ).letter ( ' ' ).real ( turn.z ).letter ( ' ' ).real ( turn.w ).get ( ) );
		fine = fine && journal_set ( doc, made, "scale.value", stock::writer ( ).real ( size.x ).letter ( ' ' ).real ( size.y ).letter ( ' ' ).real ( size.z ).get ( ) );

		if ( fine && file.empty ( ) )
			fine = journal_set ( doc, made, "mesh_3d.shape", stock::writer ( ).natural ( what.shape ).get ( ) );

		if ( fine && !file.empty ( ) )
			fine = journal_set ( doc, made, "model_3d.path", actions_quoted ( file.get ( ) ).get ( ) );

		if ( fine )
			fine = journal_set ( doc, made, "mesh_3d.color", stock::writer ( ).real ( copy.color [ 0 ] ).letter ( ' ' ).real ( copy.color [ 1 ] ).letter ( ' ' ).real ( copy.color [ 2 ] ).letter ( ' ' ).real ( copy.color [ 3 ] ).get ( ) );

		if ( fine && !material.empty ( ) )
			fine = journal_set ( doc, made, "material_3d.file", actions_quoted ( material.get ( ) ).get ( ) );

		if ( !fine ) {

			out.message = doc.problem;

			return false;

		}

	}

	if ( !journal_remove ( doc, id, "rows_3d" ) ) {

		out.message = doc.problem;

		return false;

	}

	out.message = stock::writer ( ).number ( copies.count ( ) ).add ( copies.count ( ) == 1 ? " copy is an entity now" : " copies are entities now" ).take ( );

	return true;

}