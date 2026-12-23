#include "tests/layouts_tests/layouts_tests.h"
#include "world/layouts/listing/listing.h"
#include "world/world/world.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

const char* tests::layouts_differ ( const world::type_registry& types, const world::type_row& row, const world::type_record& type ) {

	int32_t kept = 0;

	if ( !( type.name == row.name ) || type.size != row.size || type.align != row.align || type.role != row.options.role || type.clock != row.options.clock || type.replicated != row.options.replicated || type.defaults.count ( ) != row.size )
		return "itself";

	for ( int32_t f = 0; f < row.count; f++ ) {

		const world::field_row& listed = row.fields [ f ];

		if ( listed.options.spare )
			continue;

		if ( kept >= type.fields.count ( ) )
			return listed.name;

		const world::field_record& field = type.fields [ kept ];
		int32_t record = listed.shape.record ? types.*listed.shape.record : TYPES_NONE;

		kept++;

		if ( !( field.name == listed.name ) || field.kind != listed.shape.kind || field.offset != listed.offset || field.count != listed.shape.count || field.record != record || field.names.count ( ) != listed.options.names.count )
			return listed.name;

		if ( world::field_bytes ( types, field ) != listed.size || !stock::bytes_equal ( type.defaults.data ( ) + field.offset, static_cast < const uint8_t* > ( row.fresh ) + listed.offset, listed.size ) )
			return listed.name;

	}

	return kept == type.fields.count ( ) ? nullptr : "a field with no row";

}

bool tests::layouts_mirrored ( const world::type_registry& types, int32_t id, const code::model& mirror, const code::model_type& type ) {

	const world::type_record& record = types.types [ id ];

	if ( !type.builtin || static_cast < int32_t > ( type.role ) != static_cast < int32_t > ( record.role ) || type.frame != ( record.clock == world::type_clock::FRAME ) || type.fields.count ( ) != record.fields.count ( ) )
		return false;

	for ( int32_t f = 0; f < record.fields.count ( ); f++ ) {

		const world::field_record& field = record.fields [ f ];
		const code::model_field& mirrored = type.fields [ f ];
		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;

		if ( !( mirrored.name == field.name ) || static_cast < int32_t > ( mirrored.kind ) != static_cast < int32_t > ( field.kind ) || mirrored.count != field.count )
			return false;

		if ( nested ? mirrored.record < 0 || !( mirror.types [ mirrored.record ].register_name == nested->name ) : mirrored.record >= 0 )
			return false;

	}

	return true;

}

void tests::layouts_reach_the_registry ( check& report ) {

	world::world game;

	world::world_start ( game );

	for ( int32_t i = 0; i < world::listing_count; i++ ) {

		const world::type_row& row = world::listing_rows [ i ];
		const world::type_record* type = world::types_at ( game.types, game.types.*row.slot );
		const char* wrong = type ? layouts_differ ( game.types, row, *type ) : "itself";

		report.expect ( type != nullptr, stock::writer ( ).add ( row.name ).add ( " is registered" ).get ( ) );
		report.expect ( !wrong, stock::writer ( ).add ( row.name ).add ( " is registered as its rows declare it, not " ).add ( wrong ? wrong : "" ).get ( ) );

	}

}

void tests::layouts_name_every_byte ( check& report ) {

	for ( int32_t i = 0; i < world::listing_count; i++ ) {

		const world::type_row& row = world::listing_rows [ i ];
		int32_t end = 0;

		for ( int32_t f = 0; f < row.count && row.fields [ f ].offset == end; f++ )
			end += row.fields [ f ].size;

		report.same ( end, row.size, stock::writer ( ).add ( row.name ).add ( " has a member at every byte, so none holds what was on the stack" ).get ( ) );

	}

}

void tests::layouts_reach_the_model ( check& report ) {

	world::world game;
	code::model mirror;
	int32_t wanted = 0;

	world::world_start ( game );
	code::model_builtins ( mirror );

	for ( int32_t i = 0; i < world::listing_count; i++ )
		wanted += world::listing_rows [ i ].options.inner ? 0 : 1;

	report.same ( mirror.types.count ( ), wanted, "the model holds every type games can name" );

	for ( const code::model_type& type : mirror.types ) {

		int32_t id = world::types_find ( game.types, type.register_name.get ( ) );

		report.expect ( id != TYPES_NONE && layouts_mirrored ( game.types, id, mirror, type ), stock::writer ( ).add ( type.name ).add ( " has the registry's fields in the model" ).get ( ) );

	}

}

void tests::layouts_start_inside_their_ranges ( check& report ) {

	world::world game;
	int32_t ranged = 0;

	world::world_start ( game );

	for ( const world::type_record& type : game.types.types ) {

		for ( const world::field_record& field : type.fields ) {

			if ( field.most <= field.least )
				continue;

			bool wide = field.kind == world::field_kind::FLOAT64;
			const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( game.types, field.record ) : nullptr;
			bool real_parts = field.kind == world::field_kind::FLOAT32 || ( nested && nested->fields.count ( ) > 0 );
			int32_t parts = nested ? nested->size / 4 : 1;

			for ( int32_t i = 0; nested && i < nested->fields.count ( ); i++ )
				real_parts = real_parts && nested->fields [ i ].kind == world::field_kind::FLOAT32;

			bool inside = wide || real_parts || field.kind == world::field_kind::UINT32 || field.kind == world::field_kind::INT32;

			for ( int32_t i = 0; i < field.count * parts && inside; i++ ) {

				const uint8_t* at = type.defaults.data ( ) + field.offset + i * ( wide ? 8 : 4 );
				float real = 0.0f;
				double fine = 0.0;
				uint32_t whole = 0;

				stock::bytes_copy ( &fine, at, wide ? 8 : 0 );
				stock::bytes_copy ( &real, at, 4 );
				stock::bytes_copy ( &whole, at, 4 );

				double value = wide ? fine : real_parts ? static_cast < double > ( real ) : field.kind == world::field_kind::UINT32 ? static_cast < double > ( whole ) : static_cast < double > ( static_cast < int32_t > ( whole ) );

				inside = value >= field.least && value <= field.most;

			}

			report.expect ( inside, stock::writer ( ).add ( type.name ).letter ( '.' ).add ( field.name ).add ( " is a number that starts inside its range" ).get ( ) );
			ranged++;

		}

	}

	report.expect ( ranged > 0, "some fields have ranges" );

}

void tests::layouts_tests ( suite& into ) {

	into.add ( "layouts_reach_the_registry", layouts_reach_the_registry );
	into.add ( "layouts_name_every_byte", layouts_name_every_byte );
	into.add ( "layouts_reach_the_model", layouts_reach_the_model );
	into.add ( "layouts_start_inside_their_ranges", layouts_start_inside_their_ranges );

}