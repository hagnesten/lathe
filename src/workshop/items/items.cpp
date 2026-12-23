#include "workshop/items/items.h"
#include "workshop/journal/journal.h"
#include "workshop/resting/resting.h"
#include "play/altering/altering.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::items_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; the selection when left out" };
	const argument_row field = { .name = "field", .tip = "The list, as type.field", .required = true };
	const action_row rows [ ] = {
		{
			.name = "list_add",
			.title = "Add list item",
			.shape = gui::glyph::ADD,
			.description = "Puts a new item into a list of a component, in the running game while it plays. Without values it is a copy of the item before it, or a fresh one in an empty list. One item is set with field_set and the list's name with the item's number, counted from 0, as in game::route.steps.2.",
			.menu = "Component/Add list item",
			.keywords = "array element insert append buffer new",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = items_change,
			.arguments = {
				field,
				{ .name = "place", .kind = argument_kind::WHOLE, .tip = "The number it gets, counted from 0; the end when left out", .least = 0.0 },
				{ .name = "values", .tip = "The item's values, written as in scene files" },
				id
			}
		},
		{
			.name = "list_remove",
			.title = "Remove list item",
			.shape = gui::glyph::REMOVE,
			.description = "Takes one item out of a list of a component, in the running game while it plays. Those after it move up.",
			.menu = "Component/Remove list item",
			.keywords = "array element delete erase buffer",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = items_change,
			.arguments = {
				field,
				{ .name = "from", .kind = argument_kind::WHOLE, .tip = "The item's number, counted from 0", .required = true, .least = 0.0 },
				id
			}
		},
		{
			.name = "list_move",
			.title = "Move list item",
			.shape = gui::glyph::LIST,
			.description = "Moves one item of a list of a component to another place in it, in the running game while it plays.",
			.menu = "Component/Move list item",
			.keywords = "array element reorder sort order up down buffer",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = items_change,
			.arguments = {
				field,
				{ .name = "from", .kind = argument_kind::WHOLE, .tip = "The item's number, counted from 0", .required = true, .least = 0.0 },
				{ .name = "place", .kind = argument_kind::WHOLE, .tip = "The number it has afterwards", .required = true, .least = 0.0 },
				id
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::items_read ( const world::world& in, world::entity one, int32_t type, const world::field_record& field, stock::list < stock::text >& out ) {

	const uint8_t* cell = world::world_read ( in, one, type );
	int32_t size = world::field_item_size ( in.types, field );
	world::store_handle handle;

	out.clear ( );

	if ( !cell || size <= 0 )
		return false;

	stock::bytes_copy ( &handle, cell + field.offset, sizeof ( handle ) );

	const world::field_record item = world::field_items ( in.types, field, size );
	int32_t count = world::store_size ( in.data, handle ) / size;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::lines_writer written;

		world::scene_write_field ( in, item, world::store_bytes ( in.data, handle ) + i * size, written );
		out.push ( stock::text ( written.out.get ( ), written.out.size ( ) ) );

	}

	return true;

}

stock::text workshop::items_fresh ( const world::world& in, const world::field_record& field ) {

	int32_t size = world::field_item_size ( in.types, field );
	const world::type_record* nested = world::types_at ( in.types, field.item_record );
	stock::list < uint8_t > bytes;
	stock::lines_writer written;

	bytes.resize ( size );

	if ( nested )
		stock::bytes_copy ( bytes.data ( ), nested->defaults.data ( ), size );

	world::scene_write_field ( in, world::field_items ( in.types, field, size ), bytes.data ( ), written );

	return stock::text ( written.out.get ( ), written.out.size ( ) );

}

bool workshop::items_given ( const action_values& given, const char* name ) {

	const char* letters = given.get ( name );

	return letters && letters [ 0 ];

}

bool workshop::items_place ( const action_values& given, const char* name, int32_t most, int32_t& place, stock::text& why ) {

	int64_t at = place;

	if ( items_given ( given, name ) )
		stock::scan_number ( given.get ( name ), stock::length ( given.get ( name ) ), at );

	if ( at < 0 || at > most ) {

		why = most < 0 ? stock::text ( "the list is empty" ) : stock::writer ( ).add ( name ).add ( " goes from 0 to " ).number ( most ).add ( " here" ).take ( );

		return false;

	}

	place = static_cast < int32_t > ( at );

	return true;

}

bool workshop::items_edit ( const world::world& in, const world::field_record& field, const action_values& given, stock::list < stock::text >& rows, stock::text& why ) {

	bool removes = items_given ( given, "from" );
	bool places = !removes || items_given ( given, "place" );
	int32_t from = -1;
	stock::text item;

	if ( removes ) {

		if ( !items_place ( given, "from", rows.count ( ) - 1, from, why ) )
			return false;

		item = rows [ from ];
		rows.remove ( from );

	}

	int32_t place = rows.count ( );

	if ( !places )
		return true;

	if ( !items_place ( given, "place", rows.count ( ), place, why ) )
		return false;

	if ( !removes ) {

		stock::text values ( given.get ( "values" ) );

		item = !values.empty ( ) ? values : place > 0 ? rows [ place - 1 ] : items_fresh ( in, field );

	}

	rows.insert ( place, stock::move ( item ) );

	return true;

}

bool workshop::items_change ( action_context& at, const action_values& given, action_result& out ) {

	bool live = at.playing && at.play && at.play->in;
	const world::world& in = live ? *at.play->in : *at.doc->in;
	stock::text whole ( given.get ( "field" ) );
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? world::types_find ( in.types, whole.part ( 0, dot ).get ( ) ) : TYPES_NONE;
	const world::type_record* record = world::types_at ( in.types, type );
	const world::field_record* field = record ? world::types_field ( *record, whole.part ( dot + 1, whole.size ( ) - dot - 1 ).get ( ) ) : nullptr;
	stock::list < uint64_t > ids;
	int32_t changed = 0;

	if ( !field || !world::field_lists ( *field ) ) {

		out.message = stock::writer ( ).add ( whole ).add ( " is not a list whose items can be edited" ).take ( );

		return false;

	}

	if ( items_given ( given, "id" ) )
		ids.push ( actions_id ( given.get ( "id" ) ) );
	else
		ids = at.selection;

	for ( uint64_t id : ids ) {

		world::entity one = world::scenes_find ( in, id );
		stock::list < stock::text > rows;
		stock::writer line;
		stock::text said;

		if ( !one.valid ( ) || !items_read ( in, one, type, *field, rows ) )
			continue;

		if ( !items_edit ( in, *field, given, rows, out.message ) )
			return false;

		for ( int32_t i = 0; i < rows.count ( ); i++ )
			line.add ( i > 0 ? " " : "" ).add ( rows [ i ] );

		stock::text values = line.take ( );

		if ( live ? !play::altering_set ( *at.play, id, whole.get ( ), values.get ( ), out.message ) : !resting_set ( at, id, whole.get ( ), values.get ( ), said ) )
			return false;

		changed++;

	}

	if ( changed == 0 ) {

		out.message = ids.empty ( ) ? stock::text ( "select entities first, or name one with id" ) : stock::writer ( ).add ( "none of them has " ).add ( record->name ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( "changed " ).add ( whole ).add ( " on " ).number ( changed ).add ( changed == 1 ? " entity" : " entities" ).take ( );

	return true;

}