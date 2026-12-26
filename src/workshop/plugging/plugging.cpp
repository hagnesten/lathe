#include "workshop/plugging/plugging.h"
#include "workshop/grounding/grounding.h"
#include "workshop/naming/naming.h"
#include "workshop/rigging/rigging.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"

void workshop::plugging_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "snap_join",
			.title = "Join at snap points",
			.description = "Moves an entity so that the nearest snap_3d on it or below it lies on one of another part that fits it, front to front. Points that are already joined are left out. It is one step.",
			.menu = "Entity/World/Join at snap points",
			.keywords = "socket sockets modular kit wall pipe corridor connect attach align plug",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = plugging_run,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to move, as @id", .required = true },
				{ .name = "reach", .kind = argument_kind::NUMBER, .tip = "How far away the other point may be, in meters; none takes the nearest wherever it is", .least = 0.0 }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::plugging_points ( const world::world& in, uint32_t scene, world::entity moving, stock::list < plug_point >& own, stock::list < plug_point >& others ) {

	if ( in.types.snap_3d < 0 )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		lathe::snap_3d rule;
		plug_point made;

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.snap_3d ) || !world::scene_within ( in, one, scene ) || !world::world_shown ( in, one ) || !world::cells_read ( in, one, in.types.snap_3d, rule ) )
			continue;

		made.one = one;
		made.placed = play::drawing_place ( in, one );
		made.kind = world::cells_text ( in, rule.kind );
		made.fits = world::cells_text ( in, rule.fits );
		made.reach = rule.reach;
		made.turn = rule.turn;
		( one == moving || world::hierarchy_descends ( in, one, moving ) ? own : others ).push ( made );

	}

}

bool workshop::plugging_accepts ( const plug_point& one, const plug_point& other ) {

	const char* words = one.fits;

	if ( !words [ 0 ] )
		return stock::equal ( one.kind, other.kind );

	while ( words [ 0 ] ) {

		int32_t size = 0;

		while ( words [ size ] && words [ size ] != ' ' )
			size++;

		if ( size > 0 && stock::text ( words, size ) == other.kind )
			return true;

		words += words [ size ] ? size + 1 : size;

	}

	return false;

}

bool workshop::plugging_find ( const world::world& in, uint32_t scene, world::entity moving, float most, plug_fit& out ) {

	stock::list < plug_point > own;
	stock::list < plug_point > others;
	bool found = false;

	plugging_points ( in, scene, moving, own, others );

	if ( own.empty ( ) )
		return false;

	auto apart = [ & ] ( const plug_point& one, const plug_point& other ) {

		return stock::length ( stock::relative ( one.placed.position, other.placed.position ) );

	};

	for ( const plug_point& to : others ) {

		bool taken = false;

		for ( const plug_point& other : others )
			taken = taken || ( other.one != to.one && world::hierarchy_parent ( in, other.one ) != world::hierarchy_parent ( in, to.one ) && plugging_accepts ( to, other ) && plugging_accepts ( other, to ) && apart ( to, other ) < PLUGGING_CLOSE );

		if ( taken )
			continue;

		for ( const plug_point& from : own ) {

			float gap = apart ( from, to );
			float reach = most >= 0.0f ? most : stock::max ( from.reach, to.reach );

			if ( gap > reach || ( found && gap >= out.gap ) || !plugging_accepts ( from, to ) || !plugging_accepts ( to, from ) )
				continue;

			world::placed_transform root = play::drawing_place ( in, moving );
			stock::quaternion turn;

			if ( from.turn && to.turn )
				turn = stock::normalize ( to.placed.rotation * stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float ) * stock::conjugate ( from.placed.rotation ) );

			stock::vector3 arm = stock::rotate ( turn, stock::relative ( root.position, from.placed.position ) );

			out.from = from.one;
			out.to = to.one;
			out.gap = gap;
			out.rotation = stock::normalize ( turn * root.rotation );
			out.position = { to.placed.position.x + static_cast < double > ( arm.x ), to.placed.position.y + static_cast < double > ( arm.y ), to.placed.position.z + static_cast < double > ( arm.z ) };
			found = true;

		}

	}

	return found;

}

bool workshop::plugging_set ( document& doc, uint64_t id, const plug_fit& fit ) {

	const world::world& in = *doc.in;
	world::entity above = world::hierarchy_parent ( in, journal_entity ( doc, id ) );
	stock::vector3d spot = fit.position;
	stock::quaternion turn = fit.rotation;

	if ( above.valid ( ) ) {

		world::placed_transform base = play::drawing_place ( in, above );
		stock::vector3 inner = grounding_into ( base, spot );

		spot = { static_cast < double > ( inner.x ), static_cast < double > ( inner.y ), static_cast < double > ( inner.z ) };
		turn = stock::normalize ( stock::conjugate ( base.rotation ) * turn );

	}

	return journal_set ( doc, id, "position.value", stock::writer ( ).real ( spot.x ).letter ( ' ' ).real ( spot.y ).letter ( ' ' ).real ( spot.z ).get ( ) ) &&
		journal_set ( doc, id, "rotation.value", stock::writer ( ).real ( turn.x ).letter ( ' ' ).real ( turn.y ).letter ( ' ' ).real ( turn.z ).letter ( ' ' ).real ( turn.w ).get ( ) );

}

bool workshop::plugging_join ( document& doc, uint64_t id ) {

	world::entity one = journal_entity ( doc, id );
	plug_fit fit;

	return one.valid ( ) && plugging_find ( *doc.in, journal_span ( doc ), one, -1.0f, fit ) && plugging_set ( doc, id, fit );

}

bool workshop::plugging_run ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	plug_fit fit;

	if ( !one.valid ( ) )
		return false;

	if ( !plugging_find ( *doc.in, journal_span ( doc ), one, static_cast < float > ( rigging_number ( given, "reach", 1.0e30 ) ), fit ) ) {

		out.message = stock::text ( "nothing free fits: both parts need a snap_3d of kinds that join" );

		return false;

	}

	stock::text to = naming_title ( *doc.in, fit.to );

	if ( !plugging_set ( doc, id, fit ) ) {

		out.message = doc.problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( world::scene_key ( *doc.in, fit.to ) ).take ( );
	out.message = stock::writer ( ).add ( "joined to " ).add ( to ).take ( );

	return true;

}