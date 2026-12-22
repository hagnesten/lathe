#include "content/settings/ruling/ruling.h"
#include "content/parcels/parcels.h"
#include "content/settings/defaults/defaults.h"
#include "os/files/files/files.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::ruling_is ( const stock::text& path ) {

	stock::text name = stock::path_name ( path );

	return name == RULING_FILE || name == DEFAULTS_FILE;

}

bool content::ruling_make ( const stock::text& match, const stock::text& word, const stock::text& value, import_rule& out, stock::text& why ) {

	const char* const deeds [ ] = { "rename", "folder", "label", "skip" };
	const known_setting* setting = ruling_setting_named ( word );
	stock::writer said;

	out = import_rule ( );
	out.match = match;
	out.word = word;
	out.value = value;
	out.deed = rule_deed::SETTING;

	for ( int32_t i = 0; i < 4; i++ )
		if ( word == deeds [ i ] )
			out.deed = static_cast < rule_deed > ( i );

	stock::writer spelled;

	for ( int32_t i = 0; i < value.size ( ); i++ )
		spelled.letter ( value [ i ] == '*' ? 'a' : value [ i ] );

	stock::text shown = spelled.take ( );

	if ( match.empty ( ) || match.size ( ) > RULING_MATCH_MOST || match.find ( "/" ) >= 0 || match.find ( "\\" ) >= 0 || match.find ( "\n" ) >= 0 || ruling_stars ( match ) > RULING_STARS_MOST )
		said.add ( "a rule starts with a file name such as SM_*, with up to " ).number ( RULING_STARS_MOST ).add ( " stars and no folder" );
	else if ( out.deed == rule_deed::SETTING && !setting )
		said.add ( "a rule does rename, folder, label, skip or an import setting such as green, not " ).add ( word.empty ( ) ? stock::text ( "nothing" ) : word );
	else if ( setting && !known_fits ( *setting, value.get ( ) ) )
		said.add ( setting->name ).add ( " cannot be " ).add ( value.empty ( ) ? stock::text ( "nothing" ) : value );
	else if ( out.deed == rule_deed::RENAME && ( ruling_stars ( value ) > ruling_stars ( match ) || value.find ( "/" ) >= 0 || !parcels_fits ( shown ) ) )
		said.add ( "a new name is a file name with no more stars than " ).add ( match ).add ( " has, each standing for what that star found" );
	else if ( out.deed == rule_deed::FOLDER && !parcels_fits ( value ) )
		said.add ( "a rule's folder is named from where the file was going, such as source or art/source" );
	else if ( out.deed == rule_deed::LABEL && !ruling_label_fits ( value ) )
		said.add ( "a label is one word without commas" );
	else if ( out.deed == rule_deed::SKIP && !value.empty ( ) )
		said.add ( "skip takes nothing after it" );

	why = said.take ( );

	return why.empty ( );

}

const content::known_setting* content::ruling_setting_named ( const stock::text& word ) {

	for ( const known_setting& one : known_settings )
		if ( word == one.name )
			return &one;

	return nullptr;

}

int32_t content::ruling_stars ( const stock::text& words ) {

	int32_t count = 0;

	for ( int32_t i = 0; i < words.size ( ); i++ )
		count += words [ i ] == '*' ? 1 : 0;

	return count;

}

bool content::ruling_label_fits ( const stock::text& label ) {

	for ( int32_t i = 0; i < label.size ( ); i++ )
		if ( static_cast < uint8_t > ( label [ i ] ) <= ' ' || label [ i ] == ',' )
			return false;

	return !label.empty ( ) && label.size ( ) <= RULING_MATCH_MOST;

}

bool content::ruling_matches ( const stock::text& match, const stock::text& name, stock::list < stock::text >& taken ) {

	int32_t starts [ RULING_STARS_MOST ];
	int32_t ends [ RULING_STARS_MOST ];
	int32_t star = -1;
	int32_t stars = 0;
	int32_t at = 0;
	int32_t in = 0;

	taken.clear ( );

	while ( in < name.size ( ) || at < match.size ( ) ) {

		if ( at < match.size ( ) && match [ at ] == '*' ) {

			if ( stars == RULING_STARS_MOST )
				return false;

			star = at++;
			starts [ stars ] = in;
			ends [ stars++ ] = in;

		} else if ( at < match.size ( ) && in < name.size ( ) && ( match [ at ] == '?' || stock::lower ( match [ at ] ) == stock::lower ( name [ in ] ) ) ) {

			at++;
			in++;

		} else if ( star >= 0 && ends [ stars - 1 ] < name.size ( ) ) {

			at = star + 1;
			in = ++ends [ stars - 1 ];

		} else {

			return false;

		}

	}

	for ( int32_t i = 0; i < stars; i++ )
		taken.push ( name.part ( starts [ i ], ends [ i ] - starts [ i ] ) );

	return true;

}

stock::text content::ruling_rename ( const stock::text& to, const stock::text& name, const stock::list < stock::text >& taken ) {

	stock::writer made;
	stock::text ending = stock::path_extension ( name );
	int32_t star = 0;

	for ( int32_t i = 0; i < to.size ( ); i++ ) {

		if ( to [ i ] != '*' )
			made.letter ( to [ i ] );
		else if ( star < taken.count ( ) )
			made.add ( taken [ star++ ] );

	}

	if ( !ending.empty ( ) && !stock::equal_folded ( stock::path_extension ( stock::text ( made.get ( ), made.size ( ) ) ).get ( ), ending.get ( ) ) )
		made.letter ( '.' ).add ( ending );

	stock::text named = made.take ( );

	return parcels_fits ( named ) && !stock::path_stem ( named ).empty ( ) ? named : name;

}

stock::text content::ruling_text ( const stock::list < import_rule >& from ) {

	stock::lines_writer out;

	out.out.add ( RULING_HEADER ).letter ( '\n' );

	for ( const import_rule& one : from ) {

		stock::lines_word ( out, "rule" );
		stock::lines_text ( out, one.match.get ( ), one.match.size ( ) );
		stock::lines_word ( out, one.word.get ( ) );

		if ( one.deed != rule_deed::SKIP )
			stock::lines_text ( out, one.value.get ( ), one.value.size ( ) );

		stock::lines_end ( out );

	}

	return out.out.take ( );

}

bool content::ruling_parse ( const char* letters, int32_t size, stock::list < import_rule >& out, stock::text& why ) {

	stock::lines_document read;
	stock::list < import_rule > made;

	out.clear ( );

	const stock::lines_token* version = stock::lines_read ( letters, size, read ) ? stock::lines_token_at ( read, 0, 2 ) : nullptr;

	if ( !version || !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "rules" ) || version->kind != stock::lines_kind::NUMBER || version->integer != 1 ) {

		why = stock::text ( "does not start with " RULING_HEADER );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* match = stock::lines_token_at ( read, line, 1 );
		const stock::lines_token* word = stock::lines_token_at ( read, line, 2 );
		const stock::lines_token* value = stock::lines_token_at ( read, line, 3 );
		int32_t count = stock::lines_tokens ( read, line );
		import_rule one;
		stock::text problem;

		if ( count == 0 )
			continue;

		if ( !stock::lines_word_is ( read, line, 0, "rule" ) || count < 3 || count > 4 || match->kind != stock::lines_kind::TEXT || word->kind != stock::lines_kind::WORD || ( value && value->kind != stock::lines_kind::TEXT ) )
			problem = stock::text ( "a line is rule, a name in quotes, what to do and with what in quotes" );
		else if ( made.count ( ) == RULING_MOST )
			problem = stock::writer ( ).add ( "a folder has at most " ).number ( RULING_MOST ).add ( " rules" ).take ( );
		else
			ruling_make ( stock::text ( stock::lines_letters ( read, match ), match->text_size ), stock::text ( stock::lines_letters ( read, word ), word->text_size ), value ? stock::text ( stock::lines_letters ( read, value ), value->text_size ) : stock::text ( ), one, problem );

		if ( !problem.empty ( ) ) {

			why = stock::writer ( ).add ( "rule " ).number ( line ).add ( ": " ).add ( problem ).take ( );

			return false;

		}

		made.push ( stock::move ( one ) );

	}

	out = stock::move ( made );

	return true;

}

bool content::ruling_load ( const stock::text& folder, stock::list < import_rule >& out, stock::text& why ) {

	stock::text path = stock::path_join ( folder, RULING_FILE );
	stock::list < uint8_t > bytes;
	stock::text problem ( "cannot be read" );
	int64_t size = 0;
	os::file_error looked = os::file_size ( path, size );

	out.clear ( );

	if ( looked == os::file_error::NOT_FOUND )
		return true;

	if ( looked == os::file_error::NONE && size <= RULING_BYTES_MOST && os::file_load ( path, bytes ) == os::file_error::NONE && ruling_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, problem ) )
		return true;

	why = stock::writer ( ).add ( path ).letter ( ' ' ).add ( problem ).take ( );

	return false;

}

bool content::ruling_gather ( const stock::text& root, const stock::text& folder, stock::list < import_rule >& out, stock::text& why ) {

	stock::list < stock::text > folders;
	stock::text at = folder;

	out.clear ( );

	for ( int32_t step = 0; step < DEFAULTS_DEEPEST && stock::path_holds ( root, at ); step++ ) {

		folders.push ( at );
		at = stock::path_parent ( at );

	}

	for ( int32_t i = folders.count ( ) - 1; i >= 0; i-- ) {

		stock::list < import_rule > rules;

		if ( !ruling_load ( folders [ i ], rules, why ) )
			return false;

		for ( const import_rule& one : rules )
			out.push ( one );

	}

	return true;

}

bool content::ruling_moves ( const stock::list < import_rule >& rules ) {

	for ( const import_rule& one : rules )
		if ( one.deed == rule_deed::RENAME || one.deed == rule_deed::FOLDER || one.deed == rule_deed::SKIP )
			return true;

	return false;

}

void content::ruling_judge ( const stock::list < import_rule >& rules, const stock::text& name, ruled_file& out ) {

	stock::list < stock::text > taken;

	out = ruled_file ( );
	out.name = name;

	for ( const import_rule& one : rules ) {

		if ( !ruling_matches ( one.match, name, taken ) )
			continue;

		if ( one.deed == rule_deed::RENAME )
			out.name = ruling_rename ( one.value, name, taken );
		else if ( one.deed == rule_deed::FOLDER )
			out.folder = one.value;
		else if ( one.deed == rule_deed::LABEL && !out.labels.has ( one.value ) )
			out.labels.push ( one.value );
		else if ( one.deed == rule_deed::SKIP )
			out.skipped = true;

	}

}

const char* content::ruling_setting ( const stock::list < import_rule >& rules, const stock::text& name, const known_setting& rule ) {

	stock::list < stock::text > taken;
	const char* found = "";

	for ( const import_rule& one : rules )
		if ( one.deed == rule_deed::SETTING && one.word == rule.name && ruling_matches ( one.match, name, taken ) )
			found = one.value.get ( );

	return found;

}