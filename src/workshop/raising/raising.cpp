#include "workshop/raising/raising.h"
#include "workshop/blocking/blocking.h"
#include "workshop/errands/errands.h"
#include "workshop/scripting/scripting.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/records/records.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::raising_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "builders_run",
			.title = "Build again",
			.description = "Runs the builders of the game's code again and replaces the objects they made, for one entity or for every entity that has what a builder takes. Use it after changing a builder's code. It is one step.",
			.menu = "Entity/Built objects/Build again",
			.keywords = "builder construct procedural generate rebuild refresh code",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = raising_again,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to build for; without one, every entity that a builder builds for" } }
		},
		{
			.name = "builders_release",
			.title = "Keep built objects",
			.description = "Turns the objects a builder made into ordinary ones to edit by hand, and takes the component they were built from off the entity so that they are not built again. It is one step.",
			.menu = "Entity/Built objects/Keep built objects",
			.keywords = "builder construct procedural bake detach unlink free own",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = raising_release,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity they were built for; without one, the selected entities" } }
		},
		{
			.name = "builders_reset",
			.title = "Undo changes by hand",
			.description = "Takes back what was changed or deleted by hand on the objects a builder made, and builds them again as the rules say. For an entity they were built for, all of them; for one of the objects, that one. It is one step.",
			.menu = "Entity/Built objects/Undo changes by hand",
			.keywords = "builder construct procedural override revert touched restore",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = raising_fresh,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "An entity with built objects, or one of the objects; the selected one when left out" } }
		}
	};

	actions_rows ( registry, rows );

}

void workshop::raising_attach ( action_context& at, document& doc ) {

	doc.raise = raising_step;
	doc.raise_for = &at;

}

void workshop::raising_step ( void* self, document& doc ) {

	action_context& at = *static_cast < action_context* > ( self );
	stock::list < uint64_t > seen;

	if ( at.playing || !at.registry )
		return;

	raising_strays ( doc );
	raising_touch ( doc );
	blocking_step ( doc );

	for ( int32_t i = 0; i < doc.pending.ops.count ( ); i++ ) {

		const journal_op& op = doc.pending.ops [ i ];
		uint64_t id = op.id;
		bool touched = false;
		stock::text why;

		if ( op.write || seen.find ( id ) >= 0 )
			continue;

		world::entity one = journal_entity ( doc, id );

		if ( !one.valid ( ) )
			continue;

		if ( op.type.empty ( ) )
			touched = op.before.empty ( ) && raising_any ( *doc.in, one );

		for ( int32_t each = 0; !op.type.empty ( ) && !touched && each < code::errands_count ( ); each++ )
			touched = raising_takes ( *code::errands_at ( each ), op.type.get ( ) );

		if ( !touched )
			continue;

		seen.push ( id );

		if ( !raising_one ( at, doc, id, why ) && doc.trouble.empty ( ) )
			doc.trouble = why;

	}

}

bool workshop::raising_takes ( const code::errand& one, const char* type ) {

	for ( const stock::text& part : one.parts )
		if ( part == type )
			return true;

	return false;

}

bool workshop::raising_ready ( const world::world& in, world::entity one, const code::errand& by ) {

	if ( !by.build || by.parts.empty ( ) )
		return false;

	for ( const stock::text& part : by.parts ) {

		int32_t type = world::types_find ( in.types, part.get ( ) );

		if ( type == TYPES_NONE || !world::world_has ( in, one, type ) )
			return false;

	}

	return true;

}

bool workshop::raising_any ( const world::world& in, world::entity one ) {

	for ( int32_t i = 0; i < code::errands_count ( ); i++ )
		if ( raising_ready ( in, one, *code::errands_at ( i ) ) )
			return true;

	return false;

}

uint64_t workshop::raising_owner ( const world::world& in, world::entity one ) {

	lathe::built mark;

	if ( !world::cells_read ( in, one, in.types.built, mark ) )
		return 0;

	world::entity by { mark.by.index, mark.by.generation };

	return world::entities_alive ( in.entities, by ) ? world::scene_key ( in, by ) : 0;

}

int32_t workshop::raising_depth ( const document& doc, uint64_t id ) {

	int32_t depth = 0;

	while ( id && depth <= RAISING_DEEPEST ) {

		world::entity one = journal_entity ( doc, id );

		id = one.valid ( ) ? raising_owner ( *doc.in, one ) : 0;
		depth += id ? 1 : 0;

	}

	return depth;

}

void workshop::raising_products ( const world::world& in, uint64_t owner, stock::list < uint64_t >& out ) {

	stock::list < int32_t > orders;

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.built ) || raising_owner ( in, one ) != owner )
			continue;

		int32_t order = world::scene_order ( in, one );
		int32_t place = orders.count ( );

		while ( place > 0 && orders [ place - 1 ] > order )
			place--;

		orders.insert ( place, order );
		out.insert ( place, world::scene_key ( in, one ) );

	}

}

void workshop::raising_family ( const world::world& in, uint64_t owner, stock::list < uint64_t >& out ) {

	stock::list < uint64_t > made;

	raising_products ( in, owner, out );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		raising_products ( in, out [ i ], made );

		for ( uint64_t id : made )
			if ( id != owner && out.find ( id ) < 0 )
				out.push ( id );

	}

}

bool workshop::raising_drop ( document& doc, uint64_t id, uint64_t owner, const stock::list < uint64_t >& family ) {

	world::entity one = journal_entity ( doc, id );
	const world::entity* children = nullptr;
	stock::list < uint64_t > below;

	if ( !one.valid ( ) )
		return true;

	int32_t count = world::hierarchy_children ( *doc.in, one, children );

	for ( int32_t i = 0; i < count; i++ )
		below.push ( world::scene_key ( *doc.in, children [ i ] ) );

	for ( uint64_t child : below )
		if ( !( family.find ( child ) >= 0 ? raising_drop ( doc, child, owner, family ) : journal_move ( doc, child, owner, 0 ) ) )
			return false;

	return journal_destroy ( doc, id );

}

bool workshop::raising_clear ( document& doc, uint64_t owner ) {

	stock::list < uint64_t > family;

	raising_family ( *doc.in, owner, family );

	for ( uint64_t id : family )
		if ( !raising_drop ( doc, id, owner, family ) )
			return false;

	return true;

}

void workshop::raising_names ( const char* names, stock::list < stock::text >& out ) {

	stock::text all ( names ? names : "" );
	int32_t start = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= all.size ( ); i++ ) {

		if ( i < all.size ( ) && all [ i ] != ' ' )
			continue;

		if ( i > start )
			out.push ( all.part ( start, i - start ) );

		start = i + 1;

	}

}

void workshop::raising_touch ( document& doc ) {

	const world::world& in = *doc.in;
	int32_t count = doc.pending.ops.count ( );
	stock::list < journal_lost > lost = doc.lost;

	doc.lost.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		uint64_t id = doc.pending.ops [ i ].id;
		stock::text type = doc.pending.ops [ i ].type;
		lathe::built mark;
		stock::list < stock::text > names;
		stock::writer all;

		if ( doc.pending.ops [ i ].write || type.empty ( ) || type == "built" || type == "parent" || doc.pending.ops [ i ].before == doc.pending.ops [ i ].after || doc.raised.find ( id ) >= 0 )
			continue;

		world::entity one = journal_entity ( doc, id );

		if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.built, mark ) || !mark.key || !raising_owner ( in, one ) )
			continue;

		stock::text off = stock::writer ( ).letter ( '-' ).add ( type ).take ( );
		bool there = world::world_has ( in, one, world::types_find ( in.types, type.get ( ) ) );
		const stock::text& wanted = there ? type : off;

		raising_names ( world::cells_text ( in, mark.touched ), names );

		if ( names.find ( wanted ) >= 0 )
			continue;

		for ( const stock::text& name : names )
			if ( !( name == type ) && !( name == off ) )
				all.add ( name ).letter ( ' ' );

		all.add ( wanted );
		journal_set ( doc, id, "built.touched", actions_quoted ( all.get ( ) ).get ( ) );

	}

	for ( const journal_lost& each : lost ) {

		world::entity owner = journal_entity ( doc, each.owner );
		stock::list < uint32_t > gone;
		stock::writer all;

		if ( !owner.valid ( ) )
			continue;

		raising_gone ( in, owner, gone );

		if ( gone.find ( each.key ) >= 0 )
			continue;

		for ( uint32_t key : gone )
			all.natural ( key ).letter ( ' ' );

		all.natural ( each.key );
		journal_set ( doc, each.owner, "built_gone.keys", actions_quoted ( all.get ( ) ).get ( ) );

	}

}

void workshop::raising_gone ( const world::world& in, world::entity owner, stock::list < uint32_t >& out ) {

	lathe::built_gone kept;
	stock::list < stock::text > names;

	out.clear ( );

	if ( !world::cells_read ( in, owner, in.types.built_gone, kept ) )
		return;

	raising_names ( world::cells_text ( in, kept.keys ), names );

	for ( const stock::text& name : names )
		out.push ( static_cast < uint32_t > ( actions_id ( name.get ( ) ) ) );

}

uint32_t workshop::raising_key ( const stock::text& builder, uint32_t number ) {

	uint32_t mixed = 2166136261u;

	for ( int32_t i = 0; i < builder.size ( ); i++ )
		mixed = ( mixed ^ static_cast < uint8_t > ( builder [ i ] ) ) * 16777619u;

	return ( mixed >> 24 ) << 24 | ( number & 0xFFFFFFu );

}

void workshop::raising_save ( const document& doc, uint64_t owner, stock::list < touched_part >& out ) {

	const world::world& in = *doc.in;
	stock::list < uint64_t > made;

	out.clear ( );
	raising_products ( in, owner, made );

	for ( uint64_t id : made ) {

		world::entity one = journal_entity ( doc, id );
		lathe::built mark;
		touched_part kept;

		if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.built, mark ) || !mark.key )
			continue;

		kept.names = stock::text ( world::cells_text ( in, mark.touched ) );

		if ( kept.names.empty ( ) )
			continue;

		kept.key = mark.key;
		kept.id = id;
		raising_names ( kept.names.get ( ), kept.parts );

		for ( const stock::text& name : kept.parts ) {

			int32_t type = world::types_find ( in.types, name.get ( ) );

			kept.texts.push ( type != TYPES_NONE && world::world_has ( in, one, type ) ? journal_capture ( in, one, type ) : stock::text ( ) );

		}

		out.push ( kept );

	}

}

stock::text workshop::raising_renamed ( const stock::text& lines, uint64_t from, uint64_t to ) {

	stock::text old = stock::writer ( ).letter ( '@' ).natural ( from ).letter ( ' ' ).take ( );
	stock::writer out;
	int32_t start = 0;

	if ( from == to )
		return lines;

	while ( start < lines.size ( ) ) {

		int32_t end = lines.find ( "\n", start );
		int32_t next = end < 0 ? lines.size ( ) : end + 1;
		stock::text line = lines.part ( start, next - start );

		if ( line.starts ( old.get ( ) ) )
			out.letter ( '@' ).natural ( to ).letter ( ' ' ).add ( line.part ( old.size ( ), line.size ( ) - old.size ( ) ) );
		else
			out.add ( line );

		start = next;

	}

	return out.take ( );

}

bool workshop::raising_restore ( document& doc, uint64_t id, const touched_part& kept, stock::text& why ) {

	world::world& in = *doc.in;

	for ( int32_t i = 0; i < kept.parts.count ( ); i++ ) {

		bool off = kept.parts [ i ].starts ( "-" );
		stock::text name = off ? kept.parts [ i ].part ( 1, kept.parts [ i ].size ( ) - 1 ) : kept.parts [ i ];
		int32_t type = world::types_find ( in.types, name.get ( ) );
		world::entity one = journal_entity ( doc, id );
		stock::text ignored;

		if ( type == TYPES_NONE || !one.valid ( ) )
			continue;

		if ( off ) {

			if ( world::world_has ( in, one, type ) && !journal_remove ( doc, id, name.get ( ) ) ) {

				why = doc.problem;

				return false;

			}

			continue;

		}

		if ( kept.texts [ i ].empty ( ) )
			continue;

		stock::text before = world::world_has ( in, one, type ) ? journal_capture ( in, one, type ) : stock::text ( );
		stock::text lines = raising_renamed ( kept.texts [ i ], kept.id, id );

		if ( world::scene_apply ( in, journal_home ( doc, id ), lines.get ( ), lines.size ( ), ignored ) )
			journal_record ( doc, id, type, before, "Keep changes" );
		else if ( !before.empty ( ) )
			world::scene_apply ( in, journal_home ( doc, id ), before.get ( ), before.size ( ), ignored );

	}

	if ( journal_set ( doc, id, "built.touched", actions_quoted ( kept.names.get ( ) ).get ( ) ) )
		return true;

	why = doc.problem;

	return false;

}

bool workshop::raising_fresh ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	uint64_t id = actions_id ( given.get ( "id" ) );

	if ( !id && !at.selection.empty ( ) )
		id = at.selection.back ( );

	world::entity one = journal_entity ( doc, id );
	stock::list < uint64_t > made;
	lathe::built mark;

	if ( one.valid ( ) )
		raising_products ( in, id, made );

	bool single = made.empty ( ) && one.valid ( ) && world::cells_read ( in, one, in.types.built, mark ) && raising_owner ( in, one );
	bool holds = one.valid ( ) && world::world_has ( in, one, in.types.built_gone );

	if ( !single && made.empty ( ) && !holds ) {

		out.message = stock::text ( "select an entity with built objects, or one of them" );

		return false;

	}

	uint64_t owner = single ? raising_owner ( in, one ) : id;

	if ( single )
		made.push ( id );

	for ( uint64_t each : made ) {

		world::entity product = journal_entity ( doc, each );

		if ( !world::cells_read ( in, product, in.types.built, mark ) || !world::cells_text ( in, mark.touched ) [ 0 ] )
			continue;

		if ( !journal_set ( doc, each, "built.touched", "\"\"" ) ) {

			out.message = doc.problem;

			return false;

		}

	}

	if ( holds && !single && !journal_remove ( doc, id, "built_gone" ) ) {

		out.message = doc.problem;

		return false;

	}

	if ( !raising_one ( at, doc, owner, out.message ) )
		return false;

	out.message = stock::text ( "built as the rules say" );

	return true;

}

bool workshop::raising_run ( action_context& at, document& doc, uint64_t owner, const code::errand& by, const stock::list < touched_part >& kept, stock::text& why ) {

	world::world& in = *doc.in;
	world::entity holder = journal_entity ( doc, owner );
	stock::list < stock::list < uint64_t > > bytes;
	stock::list < const void* > parts;
	int32_t first = doc.pending.ops.count ( );

	for ( const stock::text& part : by.parts ) {

		int32_t type = world::types_find ( in.types, part.get ( ) );
		int32_t size = in.types.types [ type ].size;
		stock::list < uint64_t >& copy = bytes.emplace ( );

		copy.resize ( size / 8 + 1 );
		stock::bytes_copy ( copy.data ( ), world::world_read ( in, holder, type ), size );

	}

	for ( const stock::list < uint64_t >& copy : bytes )
		parts.push ( copy.data ( ) );

	errand_visit visit;
	lathe::desk_calls calls;
	lathe::desk desk;

	errands_calls ( calls );
	visit.at = &at;
	visit.owner = owner;
	visit.selection.push ( owner );
	desk.calls = &calls;
	desk.self = &visit;
	by.build ( desk, parts.data ( ) );

	if ( visit.refused ) {

		why = visit.refusal;

		return false;

	}

	int32_t last = doc.pending.ops.count ( );
	int32_t placed = 0;
	uint32_t number = 0;
	stock::text link = stock::writer ( ).letter ( '@' ).natural ( owner ).take ( );
	stock::list < uint32_t > gone;
	stock::list < uint64_t > dropped;
	stock::list < uint64_t > made;

	raising_gone ( in, journal_entity ( doc, owner ), gone );

	for ( int32_t i = first; i < last; i++ ) {

		const journal_op& op = doc.pending.ops [ i ];
		uint64_t id = op.id;
		world::entity one = op.write || !op.type.empty ( ) || !op.before.empty ( ) ? world::entity ( ) : journal_entity ( doc, id );

		if ( !one.valid ( ) || world::world_has ( in, one, in.types.built ) )
			continue;

		world::entity above = world::hierarchy_parent ( in, one );
		bool under = !above.valid ( ) || above == journal_entity ( doc, owner );

		int32_t keyed = visit.keyed.find ( id );

		number = keyed >= 0 ? visit.keys [ keyed ] : number + 1;

		uint32_t key = raising_key ( by.name, number );

		if ( !journal_add ( doc, id, "built" ) || !journal_set ( doc, id, "built.by", link.get ( ) ) || !journal_set ( doc, id, "built.key", stock::writer ( ).natural ( key ).get ( ) ) || ( under && !journal_move ( doc, id, owner, ++placed ) ) ) {

			why = doc.problem;

			return false;

		}

		doc.raised.push ( id );
		made.push ( id );

		if ( gone.find ( key ) >= 0 )
			dropped.push ( id );

		for ( const touched_part& each : kept )
			if ( each.key == key && !raising_restore ( doc, id, each, why ) )
				return false;

	}

	for ( uint64_t id : dropped ) {

		if ( raising_drop ( doc, id, owner, made ) )
			continue;

		why = doc.problem;

		return false;

	}

	return true;

}

bool workshop::raising_one ( action_context& at, document& doc, uint64_t owner, stock::text& why ) {

	if ( raising_depth ( doc, owner ) >= RAISING_DEEPEST || at.scripts >= SCRIPTING_DEEPEST ) {

		why = stock::text ( "builders are building for each other too deep; does one build what it is built from?" );

		return false;

	}

	stock::list < uint64_t > old;
	stock::list < uint64_t > chosen = at.selection;
	stock::text running = at.running;
	document* open = at.doc;
	scene_opener opener = at.opener;
	code_builder build = at.build;
	uint32_t active = doc.active;
	int32_t mark = doc.pending.ops.count ( );

	stock::list < touched_part > kept;
	bool raising = doc.raising;

	doc.raising = true;
	raising_products ( *doc.in, owner, old );
	raising_save ( doc, owner, kept );

	bool fine = raising_clear ( doc, owner );

	if ( !fine )
		why = doc.problem;

	for ( int32_t i = old.count ( ) - 1; i >= 0; i-- )
		doc.reuse.push ( old [ i ] );

	at.doc = &doc;
	at.opener = nullptr;
	at.build = nullptr;
	at.scripts++;
	doc.active = journal_home ( doc, owner );

	for ( int32_t i = 0; fine && i < code::errands_count ( ); i++ ) {

		code::errand by = *code::errands_at ( i );

		if ( code::errands_find ( by.name ) != code::errands_at ( i ) || !raising_ready ( *doc.in, journal_entity ( doc, owner ), by ) )
			continue;

		fine = raising_run ( at, doc, owner, by, kept, why );

		if ( !fine )
			why = stock::writer ( ).add ( by.title ).add ( " was not built: " ).add ( why ).take ( );

	}

	doc.reuse.clear ( );
	doc.raising = raising;
	doc.active = active;
	at.scripts--;
	at.build = build;
	at.opener = opener;
	at.doc = open;
	at.running = running;

	while ( !fine && doc.pending.ops.count ( ) > mark ) {

		journal_apply ( doc, doc.pending.ops.back ( ), false );
		doc.pending.ops.pop ( );

	}

	at.selection.clear ( );

	for ( uint64_t id : chosen )
		if ( journal_entity ( doc, id ).valid ( ) )
			at.selection.push ( id );

	return fine;

}

void workshop::raising_strays ( document& doc ) {

	world::world& in = *doc.in;
	stock::list < uint64_t > made;

	for ( const journal_op& op : doc.pending.ops )
		if ( !op.write && op.type.empty ( ) && op.before.empty ( ) && doc.raised.find ( op.id ) < 0 )
			made.push ( op.id );

	for ( uint64_t id : made ) {

		world::entity one = journal_entity ( doc, id );
		bool rebuilt = false;

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.built ) || made.find ( raising_owner ( in, one ) ) >= 0 )
			continue;

		for ( world::entity above = world::hierarchy_parent ( in, one ); above.valid ( ) && !rebuilt; above = world::hierarchy_parent ( in, above ) )
			rebuilt = made.find ( world::scene_key ( in, above ) ) >= 0 && raising_any ( in, above );

		doc.raising = true;

		if ( rebuilt )
			raising_drop ( doc, id, 0, made );
		else
			journal_remove ( doc, id, "built" );

		doc.raising = false;

	}

}

bool workshop::raising_again ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	uint64_t only = actions_id ( given.get ( "id" ) );
	stock::list < uint64_t > owners;

	if ( only && !journal_entity ( *at.doc, only ).valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		uint64_t id = one.valid ( ) ? world::scene_key ( in, one ) : 0;

		if ( id && ( only ? id == only : raising_owner ( in, one ) == 0 ) && raising_any ( in, one ) )
			owners.push ( id );

	}

	if ( owners.empty ( ) ) {

		out.message = stock::text ( only ? "no builder in the game's code builds for this entity" : "nothing in the scene has what a builder in the game's code takes" );

		return false;

	}

	for ( uint64_t id : owners )
		if ( !raising_one ( at, *at.doc, id, out.message ) )
			return false;

	out.message = stock::writer ( ).add ( "built for " ).number ( owners.count ( ) ).add ( owners.count ( ) == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::raising_release ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	uint64_t only = actions_id ( given.get ( "id" ) );
	stock::list < uint64_t > owners;
	stock::list < uint64_t > made;
	int32_t kept = 0;

	if ( only )
		owners.push ( only );
	else
		owners = at.selection;

	for ( uint64_t owner : owners ) {

		raising_products ( in, owner, made );

		if ( made.empty ( ) )
			continue;

		for ( uint64_t id : made )
			if ( !journal_remove ( *at.doc, id, "built" ) )
				return false;

		if ( world::world_has ( in, journal_entity ( *at.doc, owner ), in.types.built_gone ) && !journal_remove ( *at.doc, owner, "built_gone" ) )
			return false;

		kept += made.count ( );

		for ( int32_t i = 0; i < code::errands_count ( ); i++ ) {

			const code::errand& by = *code::errands_at ( i );

			if ( raising_ready ( in, journal_entity ( *at.doc, owner ), by ) && !journal_remove ( *at.doc, owner, by.parts [ 0 ].get ( ) ) )
				return false;

		}

	}

	if ( kept == 0 ) {

		out.message = stock::text ( owners.empty ( ) ? "select the entity whose built objects to keep" : "no builder has made anything for this entity" );

		return false;

	}

	out.message = stock::writer ( ).number ( kept ).add ( kept == 1 ? " object is" : " objects are" ).add ( " now yours to edit" ).take ( );

	return true;

}