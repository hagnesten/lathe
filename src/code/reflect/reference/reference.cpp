#include "code/reflect/reference/reference.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

bool code::reference_gather ( const stock::text& sdk, reference_page& out, stock::text& why ) {

	reference_reader reader;
	stock::list < uint8_t > bytes;
	stock::list < os::folder_entry > found;

	reader.into = &out;

	if ( os::file_load ( stock::path_join ( sdk, REFERENCE_WORDS ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( REFERENCE_WORDS ).add ( " in " ).add ( sdk ).take ( );

		return false;

	}

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), reader.words ) ) {

		why = stock::writer ( ).add ( REFERENCE_WORDS ).add ( " line " ).number ( reader.words.line ).add ( ": " ).add ( reader.words.problem ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < stock::lines_count ( reader.words ); i++ )
		reader.used.push ( false );

	if ( os::folder_list ( sdk, found ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read the folder " ).add ( sdk ).take ( );

		return false;

	}

	os::folder_sort ( found );

	for ( const os::folder_entry& one : found ) {

		if ( !one.name.ends ( ".h" ) || one.name == "lathe.h" || one.name == "engine.h" || one.name == "registry.h" )
			continue;

		if ( !reference_header ( reader, stock::path_join ( sdk, one.name.get ( ) ), one.name, why ) )
			return false;

	}

	for ( int32_t i = 0; i < reader.used.count ( ); i++ ) {

		stock::text key;

		if ( !reader.used [ i ] && stock::lines_words ( reader.words, i, 0, key ) )
			out.unknown.push ( key );

	}

	return true;

}

bool code::reference_header ( reference_reader& reader, const stock::text& path, const stock::text& name, stock::text& why ) {

	stock::list < uint8_t > bytes;
	source_file file;
	declared_unit unit;
	problems report;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	unit.every_function = true;
	unit.every_template = true;

	if ( !source_read ( path.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), file, report ) || !declare_read ( file, unit, report ) ) {

		stock::writer said;

		problems_write ( report, said );
		why = said.take ( );

		return false;

	}

	reference_file made;

	made.name = name;

	for ( const declaration& one : unit.declarations ) {

		if ( one.space != "lathe" || one.name.find ( "::" ) >= 0 )
			continue;

		if ( one.kind == declared_kind::FUNCTION && !made.groups.empty ( ) && made.groups.back ( ).kind == declared_kind::FUNCTION && made.groups.back ( ).name == one.name ) {

			reference_entry& earlier = made.groups.back ( ).entries [ 0 ];

			earlier.shape = stock::writer ( ).add ( earlier.shape ).letter ( '\n' ).add ( reference_call ( unit, one ) ).take ( );

			continue;

		}

		reference_group group;
		bool inner = false;

		group.kind = one.kind;
		group.name = one.name;

		if ( reference_find ( reader, one.name, group.words, inner ) && inner )
			continue;

		reader.into->named++;

		if ( group.words.empty ( ) )
			reader.into->missing.push ( one.name );

		if ( one.kind == declared_kind::STRUCT ) {

			reference_struct ( reader, unit, one, group );
			reference_methods ( reader, unit, one, group );

		} else if ( one.kind == declared_kind::ENUM ) {

			for ( const declared_value& value : one.values ) {

				reference_entry entry;

				entry.name = value.name;

				if ( reference_describe ( reader, stock::writer ( ).add ( one.name ).letter ( '.' ).add ( value.name ).take ( ), "", entry.words ) )
					group.entries.push ( stock::move ( entry ) );

			}

		} else {

			reference_entry entry;

			entry.name = one.name;
			entry.shape = reference_call ( unit, one );
			entry.words = group.words;
			group.entries.push ( stock::move ( entry ) );

		}

		made.groups.push ( stock::move ( group ) );

	}

	reader.into->files.push ( stock::move ( made ) );

	return true;

}

bool code::reference_find ( reference_reader& reader, const stock::text& key, stock::text& words, bool& inner ) {

	inner = false;

	for ( int32_t i = 0; i < stock::lines_count ( reader.words ); i++ ) {

		if ( !stock::lines_word_is ( reader.words, i, 0, key.get ( ) ) )
			continue;

		reader.used [ i ] = true;
		inner = stock::lines_word_is ( reader.words, i, 1, "inner" );

		return inner || stock::lines_words ( reader.words, i, 1, words );

	}

	return false;

}

bool code::reference_describe ( reference_reader& reader, const stock::text& key, const char* tip, stock::text& words ) {

	bool inner = false;

	words = stock::text ( tip );

	if ( words.empty ( ) )
		reference_find ( reader, key, words, inner );

	if ( inner )
		return false;

	reader.into->named++;

	if ( words.empty ( ) )
		reader.into->missing.push ( key );

	return true;

}

void code::reference_struct ( reference_reader& reader, const declared_unit& unit, const declaration& one, reference_group& group ) {

	const world::type_row* row = reference_row ( one.name );

	for ( const declared_member& member : one.members ) {

		if ( reference_spare ( member.name ) )
			continue;

		const world::field_row* field = reference_field ( row, member.name );
		reference_entry entry;

		entry.name = member.name;
		entry.shape = reference_type ( unit, member.type );

		for ( const stock::text& bound : member.bounds )
			entry.shape = stock::writer ( ).add ( entry.shape ).add ( " [ " ).add ( bound ).add ( " ]" ).take ( );

		if ( member.has_default )
			entry.fallback = member.default_text;

		if ( field && field->options.most > field->options.least )
			entry.range = stock::writer ( ).real ( field->options.least ).add ( " to " ).real ( field->options.most ).take ( );

		if ( reference_describe ( reader, stock::writer ( ).add ( one.name ).letter ( '.' ).add ( member.name ).take ( ), field ? field->options.tip : "", entry.words ) )
			group.entries.push ( stock::move ( entry ) );

	}

}

void code::reference_methods ( reference_reader& reader, const declared_unit& unit, const declaration& one, reference_group& group ) {

	for ( const declaration& method : unit.methods ) {

		if ( method.space != one.name )
			continue;

		stock::text shape = reference_call ( unit, method );
		bool again = false;

		for ( reference_entry& earlier : group.methods ) {

			if ( earlier.name != method.name )
				continue;

			earlier.shape = stock::writer ( ).add ( earlier.shape ).letter ( '\n' ).add ( shape ).take ( );
			again = true;

			break;

		}

		if ( again )
			continue;

		reference_entry entry;

		entry.name = method.name;
		entry.shape = shape;

		if ( reference_describe ( reader, stock::writer ( ).add ( one.name ).letter ( '.' ).add ( method.name ).take ( ), "", entry.words ) )
			group.methods.push ( stock::move ( entry ) );

	}

}

const world::type_row* code::reference_row ( const stock::text& name ) {

	for ( int32_t i = 0; i < world::listing_count; i++ )
		if ( name == world::listing_rows [ i ].name )
			return &world::listing_rows [ i ];

	return nullptr;

}

const world::field_row* code::reference_field ( const world::type_row* row, const stock::text& name ) {

	if ( !row )
		return nullptr;

	for ( int32_t i = 0; i < row->count; i++ )
		if ( name == row->fields [ i ].name )
			return &row->fields [ i ];

	return nullptr;

}

bool code::reference_spare ( const stock::text& name ) {

	return name.starts ( "spare" ) || name == "padding";

}

stock::text code::reference_type ( const declared_unit& unit, int32_t index ) {

	if ( index < 0 || index >= unit.types.count ( ) )
		return stock::text ( "void" );

	const type_ref& type = unit.types [ index ];
	stock::writer out;

	if ( type.is_const )
		out.add ( "const " );

	out.add ( type.name );

	if ( !type.arguments.empty ( ) ) {

		out.add ( " < " );

		for ( int32_t i = 0; i < type.arguments.count ( ); i++ )
			out.add ( i > 0 ? ", " : "" ).add ( reference_type ( unit, type.arguments [ i ] ) );

		out.add ( " >" );

	}

	if ( type.is_pointer )
		out.letter ( '*' );

	if ( type.is_reference )
		out.letter ( '&' );

	return out.take ( );

}

stock::text code::reference_call ( const declared_unit& unit, const declaration& one ) {

	stock::writer out;

	out.add ( reference_type ( unit, one.returns ) ).letter ( ' ' ).add ( one.name ).add ( " ( " );

	for ( int32_t i = 0; i < one.parameters.count ( ); i++ )
		out.add ( i > 0 ? ", " : "" ).add ( reference_type ( unit, one.parameters [ i ].type ) ).letter ( ' ' ).add ( one.parameters [ i ].name );

	out.add ( one.parameters.empty ( ) ? ")" : " )" );

	return out.take ( );

}

void code::reference_write ( const reference_page& page, stock::writer& out ) {

	out.add ( "# Reference\n\nEvery name in `lathe::`, by the header it is in. `#include \"lathe/lathe.h\"` brings them all. [The SDK](scripting.md) shows how they are used together.\n\n" );

	for ( const reference_file& file : page.files )
		if ( !file.groups.empty ( ) )
			out.add ( "- [" ).add ( file.name ).add ( "](#" ).add ( file.name.part ( 0, file.name.size ( ) - 2 ) ).add ( "h)\n" );

	for ( const reference_file& file : page.files ) {

		if ( file.groups.empty ( ) )
			continue;

		out.add ( "\n## " ).add ( file.name ).letter ( '\n' );

		for ( const reference_group& group : file.groups ) {

			out.add ( "\n### " ).add ( group.name ).add ( "\n\n" );

			if ( group.kind == declared_kind::FUNCTION ) {

				out.add ( "```cpp\n" ).add ( group.entries [ 0 ].shape ).add ( "\n```\n\n" );
				reference_cell ( group.words, out );
				out.letter ( '\n' );

				continue;

			}

			reference_cell ( group.words, out );
			out.letter ( '\n' );

			if ( !group.entries.empty ( ) )
				reference_table ( group.entries, group.kind == declared_kind::ENUM ? "Value" : "Field", group.kind == declared_kind::STRUCT, out );

			if ( !group.methods.empty ( ) )
				reference_table ( group.methods, "Method", false, out );

		}

	}

}

void code::reference_table ( const stock::list < reference_entry >& entries, const char* first, bool valued, stock::writer& out ) {

	out.add ( "\n| " ).add ( first ).add ( valued ? " | Type | Default | What it does |\n| --- | --- | --- | --- |\n" : " | What it does |\n| --- | --- |\n" );

	for ( const reference_entry& one : entries ) {

		out.add ( "| " );

		if ( valued || one.shape.empty ( ) ) {

			out.letter ( '`' ).add ( one.name ).letter ( '`' );

		} else {

			int32_t from = 0;

			for ( int32_t at = 0; at <= one.shape.size ( ); at++ ) {

				if ( at < one.shape.size ( ) && one.shape [ at ] != '\n' )
					continue;

				out.add ( from > 0 ? "<br>`" : "`" ).add ( one.shape.part ( from, at - from ) ).letter ( '`' );
				from = at + 1;

			}

		}

		if ( valued ) {

			out.add ( " | `" ).add ( one.shape ).add ( "` | " );

			if ( !one.fallback.empty ( ) )
				out.letter ( '`' ).add ( one.fallback ).letter ( '`' );

		}

		out.add ( " | " );
		reference_cell ( one.words, out );

		if ( !one.range.empty ( ) )
			out.add ( " (" ).add ( one.range ).letter ( ')' );

		out.add ( " |\n" );

	}

}

void code::reference_cell ( const stock::text& words, stock::writer& out ) {

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		if ( words [ i ] == '|' )
			out.letter ( '\\' );

		out.letter ( words [ i ] );

	}

}