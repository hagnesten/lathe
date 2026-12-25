#include "workshop/columning/columning.h"
#include "stock/strings/writer/writer.h"
#include "workshop/naming/naming.h"
#include "workshop/views/inspector/inspector.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"

void workshop::columning_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "hierarchy_columns",
			.title = "Hierarchy columns",
			.shape = gui::glyph::COLUMNS,
			.description = "Picks the columns beside the names in the Hierarchy: components and children count them, and a field such as position.value or light_3d.power shows its value. Up to four are shown, in the order given, and kept for every project.",
			.keywords = "outliner columns hierarchy tree table values list",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = columning_set,
			.arguments = { { .name = "columns", .tip = "The columns with spaces between them; none when left out" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::columning_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > wanted;
	stock::list < stock::text > kept;

	columning_split ( stock::text ( given.get ( "columns" ) ), wanted );

	for ( const stock::text& one : wanted ) {

		int32_t type = -1;
		world::field_record part;
		const world::field_record* field = nullptr;
		bool counted = one == COLUMNING_PARTS || one == COLUMNING_CHILDREN;

		if ( !counted && at.doc && !columning_field ( *at.doc->in, one, type, part, field ) ) {

			out.message = stock::writer ( ).add ( "there is no field " ).add ( one ).add ( "; name one as component.field" ).take ( );

			return false;

		}

		if ( kept.find ( one ) < 0 )
			kept.push ( one );

	}

	if ( kept.count ( ) > COLUMNING_MOST ) {

		out.message = stock::writer ( ).add ( "the Hierarchy shows at most " ).number ( COLUMNING_MOST ).add ( " columns" ).take ( );

		return false;

	}

	*at.columns = kept;
	out.message = kept.empty ( ) ? stock::text ( "the Hierarchy shows names alone" ) : stock::writer ( ).add ( "the Hierarchy shows " ).add ( columning_join ( kept ) ).take ( );

	return true;

}

bool workshop::columning_field ( const world::world& in, const stock::text& name, int32_t& type, world::field_record& part, const world::field_record*& field ) {

	int32_t dot = name.find ( "." );

	if ( dot <= 0 )
		return false;

	type = world::types_find ( in.types, name.part ( 0, dot ).get ( ) );

	if ( type < 0 || in.types.types [ type ].role != world::type_role::COMPONENT )
		return false;

	field = world::types_field ( in.types, type, name.part ( dot + 1, name.size ( ) - dot - 1 ), part );

	return field != nullptr;

}

stock::text workshop::columning_title ( const world::world& in, const stock::text& name ) {

	int32_t type = -1;
	world::field_record part;
	const world::field_record* field = nullptr;
	int32_t dot = name.find ( "." );

	if ( !columning_field ( in, name, type, part, field ) )
		return naming_label ( name.get ( ) );

	return in.types.types [ type ].fields.count ( ) == 1 ? naming_label ( name.part ( 0, dot ).get ( ) ) : naming_label ( name.part ( dot + 1, name.size ( ) - dot - 1 ).get ( ) );

}

stock::text workshop::columning_cell ( const world::world& in, world::entity one, const stock::text& name ) {

	int32_t type = -1;
	world::field_record part;
	const world::field_record* field = nullptr;

	if ( name == COLUMNING_CHILDREN ) {

		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, one, children );

		return count > 0 ? stock::writer ( ).number ( count ).take ( ) : stock::text ( );

	}

	if ( name == COLUMNING_PARTS ) {

		int32_t count = 0;

		for ( int32_t i = 0; i < in.types.types.count ( ); i++ )
			if ( in.types.types [ i ].role == world::type_role::COMPONENT && world::world_has ( in, one, i ) )
				count++;

		return stock::writer ( ).number ( count ).take ( );

	}

	if ( !columning_field ( in, name, type, part, field ) || !world::world_has ( in, one, type ) )
		return stock::text ( );

	const uint8_t* at = world::world_read ( in, one, type );

	return at ? views_field_text ( in, *field, at + field->offset ) : stock::text ( );

}

void workshop::columning_offer ( const world::world& in, world::entity picked, const stock::list < stock::text >& shown, stock::list < stock::text >& out ) {

	const char* usual [ ] = { COLUMNING_PARTS, COLUMNING_CHILDREN, "position.value" };

	out = shown;

	for ( const char* one : usual )
		if ( out.find ( stock::text ( one ) ) < 0 )
			out.push ( stock::text ( one ) );

	if ( !picked.valid ( ) )
		return;

	for ( int32_t i = 0; i < in.types.types.count ( ); i++ ) {

		const world::type_record& type = in.types.types [ i ];

		if ( type.role != world::type_role::COMPONENT || !world::world_has ( in, picked, i ) )
			continue;

		for ( const world::field_record& field : type.fields ) {

			stock::text name = stock::writer ( ).add ( type.name ).letter ( '.' ).add ( field.name ).take ( );

			bool fits = field.kind != world::field_kind::BUFFER && world::scene_values ( in, field ) <= COLUMNING_VALUES;

			if ( out.count ( ) < COLUMNING_OFFERED && fits && out.find ( name ) < 0 )
				out.push ( name );

		}

	}

}

stock::text workshop::columning_join ( const stock::list < stock::text >& columns ) {

	stock::writer out;

	for ( int32_t i = 0; i < columns.count ( ); i++ )
		out.add ( i > 0 ? " " : "" ).add ( columns [ i ] );

	return out.take ( );

}

void workshop::columning_split ( const stock::text& words, stock::list < stock::text >& out ) {

	int32_t from = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= words.size ( ); i++ ) {

		if ( i < words.size ( ) && words [ i ] != ' ' )
			continue;

		if ( i > from )
			out.push ( words.part ( from, i - from ) );

		from = i + 1;

	}

}

stock::text workshop::columning_toggled ( const stock::list < stock::text >& shown, const stock::text& name ) {

	stock::list < stock::text > next = shown;
	int32_t at = next.find ( name );

	if ( at >= 0 )
		next.remove ( at );
	else
		next.push ( name );

	return columning_join ( next );

}