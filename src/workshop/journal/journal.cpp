#include "workshop/journal/journal.h"
#include "workshop/merging/merging.h"
#include "workshop/thinning/thinning.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "world/records/records.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/patterns/patterns.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/keyed/keyed.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::journal_open ( document& doc, const char* name, world::world& in, world::scene_set& set, uint32_t scene ) {

	journal_raiser raise = doc.raise;
	void* raise_for = doc.raise_for;

	doc = document ( );
	doc.raise = raise;
	doc.raise_for = raise_for;
	doc.name = stock::text ( name ? name : "" );
	doc.in = &in;
	doc.set = &set;
	doc.scene = scene;

}

void workshop::journal_begin ( document& doc, const char* title, const char* actor ) {

	if ( doc.open )
		return;

	doc.pending = journal_step ( );
	doc.pending.title = stock::text ( title ? title : "" );
	doc.pending.actor = stock::text ( actor ? actor : "" );
	doc.raised.clear ( );
	doc.lost.clear ( );
	doc.follows = false;
	doc.open = true;

}

bool workshop::journal_end ( document& doc ) {

	if ( !doc.open )
		return false;

	if ( doc.raise && !doc.pending.ops.empty ( ) )
		doc.raise ( doc.raise_for, doc );

	doc.open = false;
	journal_merge ( doc.pending );
	journal_mark_changes ( doc );

	if ( doc.pending.ops.empty ( ) )
		return false;

	for ( journal_op& op : doc.pending.ops )
		if ( !op.write && op.scene == SCENE_NONE )
			op.scene = journal_home ( doc, op.id );

	while ( doc.steps.count ( ) > doc.at )
		doc.steps.pop ( );

	for ( journal_step& one : doc.steps )
		if ( one.own && one.state == journal_state::TAKEN_BACK )
			one.state = journal_state::PAST;

	if ( doc.shared )
		doc.sent.push ( doc.pending );
	else
		for ( journal_op& op : doc.pending.ops )
			thinning_op ( op );

	if ( doc.saved > doc.at )
		doc.saved = JOURNAL_LOST;

	doc.steps.push ( stock::move ( doc.pending ) );
	doc.at = doc.steps.count ( );
	doc.pending = journal_step ( );

	return true;

}

void workshop::journal_cancel ( document& doc ) {

	if ( !doc.open )
		return;

	journal_apply_all ( doc, doc.pending.ops, false );
	doc.pending = journal_step ( );
	doc.open = false;

}

stock::text workshop::journal_capture ( const world::world& in, world::entity one, int32_t type ) {

	stock::lines_writer out;

	if ( !world::entities_alive ( in.entities, one ) )
		return stock::text ( );

	if ( type == TYPES_NONE )
		world::scene_write_entity ( in, one, out );
	else
		world::scene_write_component ( in, one, type, out );

	if ( type != TYPES_NONE )
		world::leftovers_write ( in, one, in.types.types [ type ].name.get ( ), out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool workshop::journal_record ( document& doc, uint64_t id, int32_t type, const stock::text& before, const char* title ) {

	journal_op op;
	bool own = !doc.open;

	if ( type == TYPES_NONE && before.empty ( ) )
		journal_place_last ( doc, id );

	op.id = id;
	op.scene = journal_home ( doc, id );
	op.type = type == TYPES_NONE ? stock::text ( ) : doc.in->types.types [ type ].name;
	op.before = before;
	op.after = journal_capture ( *doc.in, journal_entity ( doc, id ), type );

	if ( own )
		journal_begin ( doc, title, "" );

	doc.pending.ops.push ( stock::move ( op ) );

	if ( own )
		journal_end ( doc );

	return true;

}

void workshop::journal_place_last ( document& doc, uint64_t id ) {

	world::world& in = *doc.in;
	world::entity made = journal_entity ( doc, id );
	int32_t last = 0;

	if ( !made.valid ( ) || world::scene_order ( in, made ) > 0 )
		return;

	uint32_t home = journal_home ( doc, id );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::scene_of ( in, one ) == home )
			last = stock::max ( last, world::scene_order ( in, one ) );

	}

	world::scene_set_order ( in, made, stock::min ( last + 1, SCENE_ORDER_MOST ) );

}

bool workshop::journal_order ( document& doc, uint64_t id, int32_t order ) {

	world::entity one = journal_entity ( doc, id );

	if ( !one.valid ( ) )
		return journal_fail ( doc, "there is no entity with that id in the document" );

	if ( world::scene_order ( *doc.in, one ) == order )
		return true;

	stock::text before = journal_capture ( *doc.in, one, TYPES_NONE );

	world::scene_set_order ( *doc.in, one, order );

	return journal_record ( doc, id, TYPES_NONE, before, "Move entity" );

}

uint64_t workshop::journal_create ( document& doc ) {

	world::entity made = world::scenes_create ( *doc.in, *doc.set, journal_into ( doc ) );
	bool again = false;

	while ( !doc.reuse.empty ( ) && !again ) {

		uint64_t known = doc.reuse.back ( );

		doc.reuse.pop ( );

		if ( !journal_entity ( doc, known ).valid ( ) )
			again = world::cells_put ( *doc.in, made, doc.in->types.scene_entry, world::own_scene_entry { known, journal_into ( doc ) } );

	}

	uint64_t id = world::scene_key ( *doc.in, made );

	journal_record ( doc, id, TYPES_NONE, stock::text ( ), "Create entity" );

	return id;

}

bool workshop::journal_destroy ( document& doc, uint64_t id ) {

	world::entity one = journal_entity ( doc, id );

	if ( !one.valid ( ) )
		return journal_fail ( doc, "there is no entity with that id in the document" );

	const world::entity* children = nullptr;

	if ( world::hierarchy_children ( *doc.in, one, children ) > 0 )
		return journal_fail ( doc, "the entity has children; destroy or move them first" );

	journal_op op;
	bool own = !doc.open;
	lathe::built mark;

	op.id = id;
	op.scene = journal_home ( doc, id );
	op.before = journal_capture ( *doc.in, one, TYPES_NONE );

	if ( own )
		journal_begin ( doc, "Destroy entity", "" );

	if ( !doc.raising && world::cells_read ( *doc.in, one, doc.in->types.built, mark ) && mark.key ) {

		world::entity by = world::cells_link ( *doc.in, mark.by );

		if ( by.valid ( ) )
			doc.lost.push ( { world::scene_key ( *doc.in, by ), mark.key } );

	}

	journal_unlink ( doc, one, doc.pending.ops );

	journal_apply ( doc, op, true );
	doc.pending.ops.push ( stock::move ( op ) );

	if ( own )
		journal_end ( doc );

	return true;

}

bool workshop::journal_set ( document& doc, uint64_t id, const char* path, const char* values ) {

	world::entity one = journal_entity ( doc, id );
	stock::text whole ( path ? path : "" );
	int32_t dot = whole.find ( "." );
	int32_t type = journal_type ( doc, dot >= 0 ? whole.part ( 0, dot ).get ( ) : whole.get ( ) );

	if ( !one.valid ( ) )
		return journal_fail ( doc, "there is no entity with that id in the document" );

	if ( type == TYPES_NONE || dot < 0 )
		return journal_fail ( doc, "a field is named as type.field, of a type kept in scenes" );

	stock::text given ( values ? values : "" );

	if ( whole.find ( "\n" ) >= 0 || whole.find ( "\r" ) >= 0 || given.find ( "\n" ) >= 0 || given.find ( "\r" ) >= 0 )
		return journal_fail ( doc, "a field's name and values are one line; they cannot hold a line break" );

	stock::text before = journal_capture ( *doc.in, one, type );
	stock::writer line;
	stock::text why;

	line.letter ( '@' ).natural ( id ).letter ( ' ' ).add ( whole ).letter ( ' ' ).add ( values ? values : "" ).letter ( '\n' );

	uint32_t home = journal_home ( doc, id );

	if ( !world::scene_set_line ( *doc.in, home, line.get ( ), line.size ( ), why ) ) {

		stock::text ignored;

		if ( !before.empty ( ) )
			world::scene_apply ( *doc.in, home, before.get ( ), before.size ( ), ignored );
		else if ( world::world_has ( *doc.in, one, type ) )
			world::world_remove ( *doc.in, one, type );

		int32_t colon = why.find ( ": " );

		if ( why.starts ( "line " ) && colon > 0 )
			why = why.part ( colon + 2, why.size ( ) - colon - 2 );

		return journal_fail ( doc, why.get ( ) );

	}

	if ( !journal_stays ( doc, id, type, before ) )
		return false;

	stock::writer title;

	title.add ( "Set " ).add ( whole );

	return journal_record ( doc, id, type, before, title.get ( ) );

}

bool workshop::journal_fill ( document& doc, uint64_t id, const char* type_name, const char* json ) {

	world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, id );
	int32_t type = journal_type ( doc, type_name );
	stock::json_document given;
	stock::text why;

	if ( !one.valid ( ) || type == TYPES_NONE )
		return journal_fail ( doc, "the entity or the type is not known" );

	if ( type == in.types.parent )
		return journal_fail ( doc, "an entity's parent is changed by moving it" );

	if ( !stock::json_read ( json ? json : "", stock::length ( json ? json : "" ), given ) )
		return journal_fail ( doc, given.problem.get ( ) );

	stock::text before = journal_capture ( in, one, type );
	bool had = world::world_has ( in, one, type );
	uint8_t* cell = had ? world::world_write ( in, one, type ) : world::world_add ( in, one, type );

	if ( !world::record_read ( in, in.types.types [ type ], cell, given, 0, why ) ) {

		if ( !had )
			world::world_remove ( in, one, type );

		return journal_fail ( doc, why.get ( ) );

	}

	if ( !journal_stays ( doc, id, type, before ) )
		return false;

	stock::writer title;

	title.add ( "Fill " ).add ( type_name );

	return journal_record ( doc, id, type, before, title.get ( ) );

}

bool workshop::journal_add ( document& doc, uint64_t id, const char* type_name ) {

	world::entity one = journal_entity ( doc, id );
	int32_t type = journal_type ( doc, type_name );

	if ( !one.valid ( ) || type == TYPES_NONE )
		return journal_fail ( doc, "the entity or the type is not known" );

	if ( world::world_has ( *doc.in, one, type ) )
		return journal_fail ( doc, "the entity already has that component" );

	world::world_add ( *doc.in, one, type );

	stock::writer title;

	title.add ( "Add " ).add ( type_name );

	return journal_record ( doc, id, type, stock::text ( ), title.get ( ) );

}

bool workshop::journal_remove ( document& doc, uint64_t id, const char* type_name ) {

	world::entity one = journal_entity ( doc, id );
	int32_t type = journal_type ( doc, type_name );

	if ( !one.valid ( ) || type == TYPES_NONE || !world::world_has ( *doc.in, one, type ) )
		return journal_fail ( doc, "the entity does not have that component" );

	stock::text before = journal_capture ( *doc.in, one, type );
	journal_op op;
	bool own = !doc.open;

	op.id = id;
	op.type = doc.in->types.types [ type ].name;
	op.before = before;

	if ( own ) {

		stock::writer title;

		title.add ( "Remove " ).add ( type_name );
		journal_begin ( doc, title.get ( ), "" );

	}

	journal_apply ( doc, op, true );
	doc.pending.ops.push ( stock::move ( op ) );

	if ( own )
		journal_end ( doc );

	return true;

}

bool workshop::journal_move ( document& doc, uint64_t id, uint64_t parent, int32_t order ) {

	world::entity one = journal_entity ( doc, id );
	world::entity holder = parent ? journal_entity ( doc, parent ) : world::entity ( );
	int32_t type = doc.in->types.parent;

	if ( !one.valid ( ) || ( parent && !holder.valid ( ) ) )
		return journal_fail ( doc, "the entity or its new parent is not in the document" );

	if ( holder.valid ( ) && ( holder == one || world::hierarchy_descends ( *doc.in, holder, one ) ) )
		return journal_fail ( doc, "an entity cannot move under itself" );

	if ( holder.valid ( ) && world::scene_of ( *doc.in, holder ) != world::scene_of ( *doc.in, one ) && !journal_follow ( doc, one, world::scene_of ( *doc.in, holder ) ) )
		return journal_fail ( doc, JOURNAL_CROSSES );

	stock::text before = journal_capture ( *doc.in, one, type );
	world::entity old = world::hierarchy_parent ( *doc.in, one );

	if ( holder.valid ( ) ) {

		world::hierarchy_set_parent ( *doc.in, one, holder, order );

	} else if ( world::world_has ( *doc.in, one, type ) ) {

		if ( old.valid ( ) )
			world::hierarchy_unlist ( *doc.in, old, one );

		world::world_remove ( *doc.in, one, type );

	}

	return journal_record ( doc, id, type, before, "Move entity" );

}

bool workshop::journal_file ( document& doc, const char* path, const stock::text& before, const stock::text& after, journal_writer write, const char* title ) {

	journal_op op;
	bool own = !doc.open;
	stock::text why;

	op.file = stock::text ( path ? path : "" );
	op.before = before;
	op.after = after;
	op.write = write;

	if ( !write || op.file.empty ( ) )
		return journal_fail ( doc, "a file change needs a path and a way to write it" );

	if ( !write ( op.file, after, why ) )
		return journal_fail ( doc, why.get ( ) );

	if ( own )
		journal_begin ( doc, title, "" );

	doc.pending.ops.push ( stock::move ( op ) );

	if ( own )
		journal_end ( doc );

	return true;

}

bool workshop::journal_undo ( document& doc ) {

	if ( doc.shared )
		return journal_turn ( doc, false );

	if ( doc.open || doc.at <= 0 )
		return false;

	journal_apply_all ( doc, doc.steps [ doc.at - 1 ].ops, false );
	doc.at--;

	return true;

}

bool workshop::journal_redo ( document& doc ) {

	if ( doc.shared )
		return journal_turn ( doc, true );

	if ( doc.open || doc.at >= doc.steps.count ( ) )
		return false;

	journal_apply_all ( doc, doc.steps [ doc.at ].ops, true );
	doc.at++;

	return true;

}

bool workshop::journal_apply ( document& doc, const journal_op& op, bool forward ) {

	if ( op.write ) {

		stock::text failed;

		return op.write ( op.file, forward ? op.after : op.before, failed ) ? true : journal_fail ( doc, failed.get ( ) );

	}

	world::world& in = *doc.in;
	stock::text joined;
	const stock::text& text = thinning_thin ( op ) ? joined : forward ? op.after : op.before;
	world::entity one = journal_entity ( doc, op.id );
	int32_t type = op.type.empty ( ) ? TYPES_NONE : journal_type ( doc, op.type.get ( ) );
	stock::text why;

	if ( thinning_thin ( op ) && !thinning_text ( doc, op, forward, joined ) )
		return journal_fail ( doc, "this changed since outside the steps, so the step cannot be taken back" );

	if ( one.valid ( ) && ( text.empty ( ) || type == TYPES_NONE ) )
		world::leftovers_drop ( in, one, op.type.empty ( ) ? nullptr : op.type.get ( ) );

	if ( !op.type.empty ( ) && type == TYPES_NONE && text.empty ( ) )
		return true;

	if ( text.empty ( ) ) {

		if ( !one.valid ( ) )
			return true;

		if ( type == TYPES_NONE || type == in.types.parent ) {

			world::entity parent = world::hierarchy_parent ( in, one );

			if ( parent.valid ( ) )
				world::hierarchy_unlist ( in, parent, one );

		}

		if ( type == TYPES_NONE )
			world::world_destroy ( in, one );
		else if ( world::world_has ( in, one, type ) )
			world::world_remove ( in, one, type );

		return true;

	}

	if ( op.type.empty ( ) && one.valid ( ) )
		journal_trim ( in, one, op.id, text );

	uint32_t home = op.scene != SCENE_NONE && journal_holds ( doc, op.scene ) ? op.scene : journal_home ( doc, op.id );

	return world::scene_apply ( in, home, text.get ( ), text.size ( ), why ) ? true : journal_fail ( doc, why.get ( ) );

}

void workshop::journal_trim ( world::world& in, world::entity one, uint64_t id, const stock::text& text ) {

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		if ( !world::scene_saved ( in, type ) || !world::world_has ( in, one, type ) )
			continue;

		stock::text line = stock::writer ( ).letter ( '@' ).natural ( id ).letter ( ' ' ).add ( in.types.types [ type ].name ).take ( );

		if ( text.find ( stock::writer ( ).add ( line ).letter ( '.' ).take ( ).get ( ) ) >= 0 || text.find ( stock::writer ( ).add ( line ).letter ( '\n' ).take ( ).get ( ) ) >= 0 )
			continue;

		if ( type == in.types.parent && world::hierarchy_parent ( in, one ).valid ( ) )
			world::hierarchy_unlist ( in, world::hierarchy_parent ( in, one ), one );

		world::world_remove ( in, one, type );

	}

}

void workshop::journal_apply_all ( document& doc, const stock::list < journal_op >& ops, bool forward ) {

	stock::list < const journal_op* > run;
	stock::group < uint64_t > ids;

	for ( int32_t i = 0; i < ops.count ( ); i++ ) {

		const journal_op& op = ops [ forward ? i : ops.count ( ) - 1 - i ];
		bool whole = !op.write && op.type.empty ( ) && !( forward ? op.after : op.before ).empty ( );

		if ( !whole || ids.has ( op.id ) || ( !run.empty ( ) && run [ 0 ]->scene != op.scene ) ) {

			journal_apply_run ( doc, run, forward );
			run.clear ( );
			ids.clear ( );

		}

		if ( whole ) {

			run.push ( &op );
			ids.add ( op.id );

		} else {

			journal_apply ( doc, op, forward );

		}

	}

	journal_apply_run ( doc, run, forward );

}

void workshop::journal_apply_run ( document& doc, const stock::list < const journal_op* >& run, bool forward ) {

	world::world& in = *doc.in;
	stock::table < uint64_t, world::entity > known;
	stock::writer whole;
	stock::text why;
	bool together = run.count ( ) > 1 && run [ 0 ]->scene != SCENE_NONE && journal_holds ( doc, run [ 0 ]->scene );

	if ( together )
		world::scene_index ( in, known );

	for ( const journal_op* op : run ) {

		const stock::text& text = forward ? op->after : op->before;
		const world::entity* one = known.find ( op->id );

		if ( one ) {

			world::leftovers_drop ( in, *one, nullptr );
			journal_trim ( in, *one, op->id, text );

		}

		whole.add ( text );

	}

	if ( together && world::scene_apply ( in, run [ 0 ]->scene, whole.get ( ), whole.size ( ), why ) )
		return;

	for ( const journal_op* op : run )
		journal_apply ( doc, *op, forward );

}

int32_t workshop::journal_turned ( const document& doc, bool forward ) {

	journal_state wanted = forward ? journal_state::TAKEN_BACK : journal_state::DONE;
	int32_t found = JOURNAL_LOST;

	for ( int32_t i = 0; i < doc.steps.count ( ); i++ ) {

		const journal_step& one = doc.steps [ i ];

		if ( !one.own || one.turning || one.state != wanted )
			continue;

		found = i;

		if ( forward )
			break;

	}

	return found;

}

bool workshop::journal_turn ( document& doc, bool forward ) {

	int32_t index = journal_turned ( doc, forward );

	if ( doc.open || index == JOURNAL_LOST )
		return false;

	journal_step made;
	const journal_step& step = doc.steps [ index ];

	made.title = stock::writer ( ).add ( forward ? "Redo " : "Undo " ).add ( step.title ).take ( );
	made.actor = step.actor;
	made.turning = true;

	for ( int32_t i = 0; i < step.ops.count ( ); i++ ) {

		journal_op op = step.ops [ forward ? i : step.ops.count ( ) - 1 - i ];

		if ( !forward ) {

			stock::text before = op.after;

			op.after = op.before;
			op.before = before;

		}

		made.ops.push ( stock::move ( op ) );

	}

	doc.steps [ index ].state = forward ? journal_state::DONE : journal_state::TAKEN_BACK;

	if ( !journal_rebase ( doc, made, true ) )
		return journal_fail ( doc, "others have changed what that step changed, so it is left as it is" );

	doc.sent.push ( made );
	doc.steps.push ( stock::move ( made ) );
	doc.at = doc.steps.count ( );

	return true;

}

bool workshop::journal_rebase ( document& doc, journal_step& step, bool careful ) {

	stock::list < journal_op > kept;

	for ( journal_op& op : step.ops ) {

		stock::text now = journal_now ( doc, op );

		op.after = op.write ? merging_file ( op.before, op.after, now ) : merging_values ( op.before, op.after, now, careful );
		op.before = now;

		if ( op.after == op.before || !journal_allowed ( doc, op ) )
			continue;

		if ( !doc.follows && !op.write && op.type.empty ( ) && op.after.empty ( ) )
			journal_unlink ( doc, journal_entity ( doc, op.id ), kept );

		if ( !journal_apply ( doc, op, true ) ) {

			journal_apply ( doc, op, false );

			continue;

		}

		if ( !op.write )
			op.after = journal_now ( doc, op );

		kept.push ( stock::move ( op ) );

	}

	step.ops = stock::move ( kept );

	return !step.ops.empty ( );

}

bool workshop::journal_allowed ( const document& doc, const journal_op& op ) {

	const world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, op.id );
	const world::entity* children = nullptr;
	stock::lines_document lines;
	stock::text parent = in.types.types [ in.types.parent ].name;

	if ( op.write )
		return true;

	if ( op.after.empty ( ) )
		return !op.type.empty ( ) || world::hierarchy_children ( in, one, children ) == 0;

	if ( !op.type.empty ( ) && !( op.type == parent ) )
		return true;

	if ( !stock::lines_read ( op.after.get ( ), op.after.size ( ), lines ) )
		return false;

	for ( int32_t line = 0; line < stock::lines_count ( lines ); line++ ) {

		const stock::lines_token* path = stock::lines_token_at ( lines, line, 1 );
		const stock::lines_token* target = stock::lines_token_at ( lines, line, 2 );

		if ( !path || !target || target->kind != stock::lines_kind::REFERENCE || !stock::text ( stock::lines_letters ( lines, path ), path->text_size ).starts ( parent.get ( ) ) )
			continue;

		world::entity holder = journal_entity ( doc, target->reference );

		if ( !holder.valid ( ) || ( one.valid ( ) && ( holder == one || world::hierarchy_descends ( in, holder, one ) ) ) )
			return false;

	}

	return true;

}

stock::text workshop::journal_words ( const document& doc, uint64_t id, const stock::text& type_name ) {

	world::entity one = journal_entity ( doc, id );
	int32_t type = type_name.empty ( ) ? TYPES_NONE : journal_type ( doc, type_name.get ( ) );
	stock::lines_writer out;

	if ( type_name.empty ( ) || type != TYPES_NONE )
		return journal_capture ( *doc.in, one, type );

	world::leftovers_write ( *doc.in, one, type_name.get ( ), out );

	return out.out.take ( );

}

stock::text workshop::journal_now ( const document& doc, const journal_op& op ) {

	if ( !op.write )
		return journal_words ( doc, op.id, op.type );

	stock::list < uint8_t > bytes;

	if ( os::file_load ( animation::shelf_full ( op.file.get ( ) ), bytes ) != os::file_error::NONE )
		return stock::text ( );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

bool workshop::journal_holds ( const document& doc, uint32_t scene ) {

	if ( scene == doc.scene )
		return true;

	for ( const scene_beside& one : doc.beside )
		if ( one.scene == scene )
			return true;

	return false;

}

bool workshop::journal_shows ( const document& doc, world::entity one ) {

	return one.valid ( ) && journal_holds ( doc, world::scene_of ( *doc.in, one ) );

}

uint32_t workshop::journal_into ( const document& doc ) {

	return doc.active != SCENE_NONE && journal_holds ( doc, doc.active ) ? doc.active : doc.scene;

}

uint32_t workshop::journal_span ( const document& doc ) {

	return doc.beside.empty ( ) ? doc.scene : SCENE_EVERY;

}

uint32_t workshop::journal_home ( const document& doc, uint64_t id ) {

	world::entity one = journal_entity ( doc, id );
	uint32_t scene = one.valid ( ) ? world::scene_of ( *doc.in, one ) : SCENE_NONE;

	return scene != SCENE_NONE ? scene : journal_into ( doc );

}

bool workshop::journal_fresh ( const document& doc, world::entity one, stock::list < uint64_t >& family ) {

	uint64_t id = world::scene_key ( *doc.in, one );
	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( *doc.in, one, children );
	bool made = false;

	for ( const journal_op& op : doc.pending.ops )
		if ( !op.write && op.id == id && op.type.empty ( ) && op.before.empty ( ) )
			made = true;

	if ( !doc.open || !made )
		return false;

	family.push ( id );

	for ( int32_t i = 0; i < count; i++ )
		if ( !journal_fresh ( doc, children [ i ], family ) )
			return false;

	return true;

}

bool workshop::journal_follow ( document& doc, world::entity one, uint32_t scene ) {

	stock::list < uint64_t > family;

	if ( !journal_fresh ( doc, one, family ) )
		return false;

	for ( uint64_t id : family )
		world::scene_rehome ( *doc.in, journal_entity ( doc, id ), scene );

	for ( journal_op& op : doc.pending.ops )
		if ( !op.write && family.find ( op.id ) >= 0 )
			op.scene = scene;

	return true;

}

uint32_t workshop::journal_reaches ( const document& doc, uint64_t id, const stock::text& lines ) {

	stock::lines_document read;
	uint32_t home = journal_home ( doc, id );

	if ( !stock::lines_read ( lines.get ( ), lines.size ( ), read ) )
		return home;

	for ( const stock::lines_token& token : read.tokens ) {

		world::entity other = token.kind == stock::lines_kind::REFERENCE ? journal_entity ( doc, token.reference ) : world::entity ( );

		if ( other.valid ( ) && world::scene_of ( *doc.in, other ) != home )
			return world::scene_of ( *doc.in, other );

	}

	return home;

}

bool workshop::journal_crosses ( const document& doc, uint64_t id, const stock::text& lines ) {

	return !doc.beside.empty ( ) && journal_reaches ( doc, id, lines ) != journal_home ( doc, id );

}

bool workshop::journal_stays ( document& doc, uint64_t id, int32_t type, const stock::text& before ) {

	world::entity one = journal_entity ( doc, id );
	stock::text now = doc.beside.empty ( ) ? stock::text ( ) : journal_capture ( *doc.in, one, type );
	uint32_t home = journal_home ( doc, id );

	if ( !journal_crosses ( doc, id, now ) )
		return true;

	if ( journal_follow ( doc, one, journal_reaches ( doc, id, now ) ) ) {

		if ( !journal_crosses ( doc, id, journal_capture ( *doc.in, one, TYPES_NONE ) ) )
			return true;

		journal_follow ( doc, one, home );

	}

	journal_op back;

	back.id = id;
	back.type = doc.in->types.types [ type ].name;
	back.before = before;
	journal_apply ( doc, back, false );

	return journal_fail ( doc, JOURNAL_CROSSES );

}

bool workshop::journal_touched ( const document& doc, uint32_t scene ) {

	if ( doc.saved == JOURNAL_LOST )
		return true;

	int32_t first = stock::min ( doc.at, doc.saved );
	int32_t last = stock::min ( stock::max ( doc.at, doc.saved ), doc.steps.count ( ) );

	for ( int32_t i = first; i < last; i++ )
		for ( const journal_op& op : doc.steps [ i ].ops )
			if ( !op.write && ( op.scene == scene || op.scene == SCENE_NONE ) )
				return true;

	return false;

}

bool workshop::journal_dirty ( const document& doc ) {

	return doc.at != doc.saved;

}

void workshop::journal_saved ( document& doc ) {

	doc.saved = doc.at;

}

void workshop::journal_merge ( journal_step& step ) {

	stock::list < journal_op > merged;

	for ( journal_op& op : step.ops ) {

		if ( !merged.empty ( ) && merged.back ( ).id == op.id && merged.back ( ).type == op.type && !op.type.empty ( ) ) {

			merged.back ( ).after = op.after;

			continue;

		}

		merged.push ( stock::move ( op ) );

	}

	step.ops = stock::move ( merged );

}

void workshop::journal_mark_gone ( document& doc, int32_t which ) {

	world::world& in = *doc.in;
	uint64_t id = doc.pending.ops [ which ].id;
	stock::list < merging_line > lines;
	world::pattern_tag tag;
	uint64_t source = 0;
	uint64_t instance = 0;

	if ( journal_entity ( doc, id ).valid ( ) )
		return;

	for ( int32_t i = which; i >= 0 && instance == 0; i-- ) {

		if ( doc.pending.ops [ i ].id != id || doc.pending.ops [ i ].write )
			continue;

		merging_split ( doc.pending.ops [ i ].before, lines );

		for ( const merging_line& line : lines ) {

			stock::lines_document read;
			stock::text letters ( line.letters, line.size );

			if ( letters.find ( "pattern_member.source " ) < 0 && letters.find ( "pattern_member.instance " ) < 0 )
				continue;

			if ( !stock::lines_read ( letters.get ( ), letters.size ( ), read ) || read.tokens.count ( ) != 3 )
				continue;

			( letters.find ( "pattern_member.source " ) >= 0 ? source : instance ) = static_cast < uint64_t > ( read.tokens [ 2 ].integer );

		}

	}

	world::entity top = journal_entity ( doc, instance );

	if ( source == 0 || instance == 0 || instance == id || !top.valid ( ) || !world::patterns_tag ( in, top, tag ) || tag.instance != instance )
		return;

	stock::text gone = world::patterns_gone ( source );

	if ( world::patterns_overridden ( tag, gone.get ( ) ) )
		return;

	journal_op marked;

	marked.id = instance;
	marked.scene = journal_home ( doc, instance );
	marked.type = in.types.types [ in.types.pattern_member ].name;
	marked.before = journal_capture ( in, top, in.types.pattern_member );
	world::patterns_mark ( tag, gone.get ( ) );
	world::patterns_tag_set ( in, top, tag );
	marked.after = journal_capture ( in, top, in.types.pattern_member );
	doc.pending.ops.push ( stock::move ( marked ) );

}

void workshop::journal_mark_changes ( document& doc ) {

	world::world& in = *doc.in;
	int32_t count = doc.pending.ops.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const journal_op& op = doc.pending.ops [ i ];
		world::entity one = op.write || op.type.empty ( ) ? world::entity ( ) : journal_entity ( doc, op.id );
		stock::list < merging_line > were;
		stock::list < merging_line > are;
		world::pattern_tag tag;

		if ( !op.write && op.type.empty ( ) && op.after.empty ( ) )
			journal_mark_gone ( doc, i );

		if ( !one.valid ( ) || !world::patterns_tag ( in, one, tag ) || op.type == in.types.types [ in.types.pattern_member ].name || world::patterns_overridden ( tag, op.type.get ( ) ) )
			continue;

		int32_t before = tag.overrides.size ( );

		merging_split ( op.before, were );
		merging_split ( op.after, are );

		if ( were.empty ( ) || are.empty ( ) )
			world::patterns_mark ( tag, op.type.get ( ) );

		for ( const merging_line& line : are ) {

			if ( were.empty ( ) || merging_same ( merging_find ( were, line ), &line ) )
				continue;

			stock::text name ( line.letters, line.name );
			int32_t space = name.find ( " " );

			world::patterns_mark ( tag, name.part ( space + 1, name.size ( ) - space - 1 ).get ( ) );

		}

		if ( tag.overrides.size ( ) == before )
			continue;

		journal_op marked;

		marked.id = op.id;
		marked.scene = op.scene;
		marked.type = in.types.types [ in.types.pattern_member ].name;
		marked.before = journal_capture ( in, one, in.types.pattern_member );
		world::patterns_tag_set ( in, one, tag );
		marked.after = journal_capture ( in, one, in.types.pattern_member );
		doc.pending.ops.push ( stock::move ( marked ) );

	}

}

void workshop::journal_unlink ( document& doc, world::entity target, stock::list < journal_op >& out ) {

	world::world& in = *doc.in;

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		const world::type_record& record = in.types.types [ type ];

		if ( !world::scene_saved ( in, type ) || type == in.types.parent || record.fields.empty ( ) )
			continue;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
			const uint8_t* cell = one != target && journal_shows ( doc, one ) ? world::world_read ( in, one, type ) : nullptr;

			if ( !cell || !journal_links ( in, record, cell, target, nullptr ) )
				continue;

			journal_op op;

			op.id = world::scene_key ( in, one );
			op.scene = world::scene_of ( in, one );
			op.type = record.name;
			op.before = journal_capture ( in, one, type );

			uint8_t* changed = world::world_write ( in, one, type );

			journal_links ( in, record, changed, target, changed );

			op.after = journal_capture ( in, one, type );
			out.push ( stock::move ( op ) );

		}

	}

}

bool workshop::journal_links ( world::world& in, const world::type_record& record, const uint8_t* cell, world::entity target, uint8_t* into ) {

	bool found = false;

	for ( const world::field_record& field : record.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( in.types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : static_cast < int32_t > ( sizeof ( world::entity ) );

		if ( world::field_lists ( field ) ) {

			world::store_handle handle;
			world::type_record listed;

			stock::bytes_copy ( &handle, cell + field.offset, sizeof ( handle ) );
			listed.fields.push ( world::field_items ( in.types, field, world::store_size ( in.data, handle ) ) );

			uint8_t* items = world::store_bytes ( in.data, handle );

			bool named = journal_links ( in, listed, items, target, into ? items : nullptr );

			if ( named && into && field.keyed )
				world::keyed_settle ( in, field, handle, false );

			found = named || found;

			continue;

		}

		if ( !nested && field.kind != world::field_kind::ENTITY )
			continue;

		for ( int32_t i = 0; i < field.count; i++ ) {

			int32_t offset = field.offset + i * width;
			world::entity link;

			if ( nested ) {

				found = journal_links ( in, *nested, cell + offset, target, into ? into + offset : nullptr ) || found;

				continue;

			}

			stock::bytes_copy ( &link, cell + offset, sizeof ( link ) );

			if ( !( link == target ) )
				continue;

			found = true;

			if ( into )
				stock::bytes_zero ( into + offset, sizeof ( link ) );

		}

	}

	return found;

}
bool workshop::journal_fail ( document& doc, const char* what ) {

	doc.problem = stock::text ( what ? what : "" );

	return false;

}

world::entity workshop::journal_entity ( const document& doc, uint64_t id ) {

	return id ? world::scenes_find ( *doc.in, id ) : world::entity ( );

}

int32_t workshop::journal_type ( const document& doc, const char* name ) {

	int32_t type = world::types_find ( doc.in->types, name ? name : "" );

	return type != TYPES_NONE && world::scene_saved ( *doc.in, type ) ? type : TYPES_NONE;

}