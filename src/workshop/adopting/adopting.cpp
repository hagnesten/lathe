#include "workshop/adopting/adopting.h"
#include "world/assets/assets.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/strings/writer/writer.h"

bool workshop::adopting_scene ( document& doc, const stock::text& base, const stock::text& now, adopted_count& out, stock::text& why ) {

	if ( doc.open ) {

		why = stock::text ( "an edit is still being made" );

		return false;

	}

	journal_begin ( doc, ADOPTING_TITLE, "" );

	if ( !adopting_merge ( doc, base, now, out, why ) ) {

		journal_cancel ( doc );

		return false;

	}

	journal_end ( doc );

	return true;

}

bool workshop::adopting_merge ( document& doc, const stock::text& base, const stock::text& now, adopted_count& out, stock::text& why ) {

	world::world old_world;
	world::world new_world;
	stock::list < compared_entity > before;
	stock::list < compared_entity > after;
	stock::list < compared_difference > differences;
	stock::list < uint64_t > leaving;
	stock::writer text;

	out = adopted_count ( );

	if ( !adopting_read ( *doc.in, doc.name.get ( ), now, new_world, after, why ) || !adopting_read ( *doc.in, doc.name.get ( ), base, old_world, before, why ) )
		return false;

	comparing_scenes ( before, after, differences );

	if ( differences.empty ( ) )
		return true;

	world::assets_share ( new_world, *doc.in );

	for ( const compared_difference& one : differences )
		if ( one.type.empty ( ) && one.change == compared_change::ADDED && !journal_entity ( doc, one.id ).valid ( ) )
			adopting_note ( doc, one.id, stock::text ( ), stock::writer ( ).letter ( '@' ).natural ( one.id ).add ( " entity\n" ).take ( ) );

	int32_t made = doc.pending.ops.count ( );

	for ( const compared_difference& one : differences ) {

		if ( one.type.empty ( ) && one.change == compared_change::REMOVED ) {

			leaving.push ( one.id );

			continue;

		}

		bool there = journal_entity ( doc, one.id ).valid ( );
		bool changes = one.change == compared_change::CHANGED && !world::world_has ( *doc.in, journal_entity ( doc, one.id ), journal_type ( doc, one.type.get ( ) ) );

		if ( !one.type.empty ( ) && ( !there || changes ) ) {

			out.kept++;

			continue;

		}

		adopting_note ( doc, one.id, one.type, stock::text ( ) );
		text.add ( one.after );
		out.changed++;

		if ( !there )
			doc.pending.ops.back ( ).before = stock::writer ( ).letter ( '@' ).natural ( one.id ).add ( " entity\n" ).take ( );

	}

	if ( text.size ( ) > 0 && !world::scene_apply ( *doc.in, doc.scene, text.get ( ), text.size ( ), why ) )
		return false;

	for ( int32_t i = made; i < doc.pending.ops.count ( ); i++ )
		doc.pending.ops [ i ].after = adopting_now ( doc, doc.pending.ops [ i ] );

	for ( const compared_difference& one : differences )
		if ( !one.type.empty ( ) && one.change == compared_change::REMOVED && journal_entity ( doc, one.id ).valid ( ) )
			for ( int32_t i = made; i < doc.pending.ops.count ( ); i++ )
				if ( doc.pending.ops [ i ].id == one.id && doc.pending.ops [ i ].type == one.type ) {

					doc.pending.ops [ i ].after = stock::text ( );
					journal_apply ( doc, doc.pending.ops [ i ], true );

				}

	adopting_remove ( doc, leaving, out );

	return true;

}

bool workshop::adopting_read ( const world::world& like, const char* name, const stock::text& text, world::world& into, stock::list < compared_entity >& out, stock::text& why ) {

	world::scene_set set;
	stock::lines_writer plain;

	world::world_start ( into );
	into.types = like.types;
	world::scenes_start ( set, 1 );

	uint32_t scene = world::scenes_load ( into, set, name, text.get ( ), text.size ( ), why );

	if ( scene == SCENE_NONE )
		return false;

	world::scenes_save ( into, scene, plain );
	comparing_split ( plain.out.get ( ), plain.out.size ( ), out );

	return true;

}

void workshop::adopting_note ( document& doc, uint64_t id, const stock::text& type, const stock::text& after ) {

	journal_op op;

	op.id = id;
	op.type = type;
	op.before = adopting_now ( doc, op );
	op.after = after;
	doc.pending.ops.push ( stock::move ( op ) );

}

stock::text workshop::adopting_now ( const document& doc, const journal_op& op ) {

	return journal_capture ( *doc.in, journal_entity ( doc, op.id ), op.type.empty ( ) ? TYPES_NONE : journal_type ( doc, op.type.get ( ) ) );

}

void workshop::adopting_remove ( document& doc, const stock::list < uint64_t >& leaving, adopted_count& out ) {

	stock::list < uint64_t > left = leaving;
	bool moved = true;

	while ( moved ) {

		moved = false;

		for ( int32_t i = left.count ( ) - 1; i >= 0; i-- ) {

			world::entity one = journal_entity ( doc, left [ i ] );
			const world::entity* children = nullptr;

			if ( one.valid ( ) && world::hierarchy_children ( *doc.in, one, children ) > 0 )
				continue;

			if ( one.valid ( ) && journal_destroy ( doc, left [ i ] ) )
				out.changed++;

			left.remove ( i );
			moved = true;

		}

	}

	out.kept += left.count ( );

}