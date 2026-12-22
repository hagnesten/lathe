#include "tests/layouts_tests/layouts_tests.h"
#include "tests/captured_layouts/captured_layouts.h"
#include "world/world/world.h"
#include "stock/codecs/hashing/hashing.h"

void tests::layouts_describe ( const world::type_registry& types, int32_t id, stock::writer& out ) {

	const world::type_record& type = types.types [ id ];
	const char* replicates [ 3 ] = { "", " sent", " kept" };

	out.add ( type.name ).letter ( ' ' ).add ( world::type_role_name ( type.role ) ).add ( type.clock == world::type_clock::FRAME ? " frame" : " tick" );
	out.add ( " size " ).number ( type.size ).add ( " align " ).number ( type.align );
	out.add ( " layout " ).hex ( type.layout_hash, 16 ).add ( " defaults " ).hex ( stock::hash_bytes ( type.defaults.data ( ), type.defaults.count ( ) ), 16 );
	out.add ( type.holds_handles ? " handles" : "" ).add ( type.replicated ? " replicated" : "" ).add ( type.interpolated ? " interpolated" : "" ).letter ( '\n' );

	for ( const world::field_record& field : type.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;

		out.letter ( '\t' ).add ( field.name ).letter ( ' ' ).add ( nested ? nested->name.get ( ) : world::field_kind_name ( field.kind ) );
		out.add ( " at " ).number ( field.offset ).add ( " count " ).number ( field.count ).add ( replicates [ field.replicate % 3 ] );

		if ( field.step > 0.0f )
			out.add ( " step " ).real ( field.step );

		if ( field.color )
			out.add ( " color" );

		if ( field.asset != TYPES_ASSET_NONE )
			out.add ( " asset " ).number ( field.asset );

		for ( const stock::text& name : field.names )
			out.letter ( ' ' ).letter ( '"' ).add ( name ).letter ( '"' );

		out.letter ( '\n' );

	}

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

void tests::layouts_match_the_captured_registry ( check& report ) {

	world::world game;
	const char* at = captured_layouts;
	int32_t seen = 0;
	int32_t before = TYPES_NONE;

	world::world_start ( game );

	while ( *at ) {

		const char* end = at;
		const char* word = at;

		while ( *word && *word != ' ' )
			word++;

		while ( *end && !( *end == '\n' && end [ 1 ] != '\t' ) )
			end++;

		stock::text name ( at, static_cast < int32_t > ( word - at ) );
		stock::text captured ( at, static_cast < int32_t > ( end - at ) );
		stock::writer now;
		int32_t id = world::types_find ( game.types, name.get ( ) );

		if ( id != TYPES_NONE )
			layouts_describe ( game.types, id, now );

		report.expect ( id != TYPES_NONE && now.take ( ).part ( 0, now.size ( ) - 1 ) == captured, stock::writer ( ).add ( name ).add ( " keeps its layout; it is now\n" ).add ( now.get ( ) ).get ( ) );
		report.expect ( id > before, stock::writer ( ).add ( name ).add ( " is registered in the captured order" ).get ( ) );
		before = id;
		seen++;
		at = *end ? end + 1 : end;

	}

	report.same ( seen, CAPTURED_LAYOUTS, "every captured type was compared" );

}

void tests::layouts_match_the_model ( check& report ) {

	world::world game;
	code::model mirror;

	world::world_start ( game );
	code::model_builtins ( mirror );
	report.same ( mirror.types.count ( ), CAPTURED_MODEL, "the model holds the SDK's types" );

	for ( const code::model_type& type : mirror.types ) {

		int32_t id = world::types_find ( game.types, type.register_name.get ( ) );
		bool open = type.register_name == "tick" || type.register_name == "input" || type.register_name == "view";
		bool same = id != TYPES_NONE && ( open ? type.fields.empty ( ) : layouts_mirrored ( game.types, id, mirror, type ) );

		if ( type.register_name == "net_input" || type.register_name == "sound_3d" || type.register_name == "feet_3d" )
			same = !same;

		report.expect ( same, stock::writer ( ).add ( type.name ).add ( " has the registry's fields in the model" ).get ( ) );

	}

}

void tests::layouts_tests ( suite& into ) {

	into.add ( "layouts_match_the_captured_registry", layouts_match_the_captured_registry );
	into.add ( "layouts_match_the_model", layouts_match_the_model );

}