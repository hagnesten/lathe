#include "stock/formats/scanning/scanning.h"
#include "stock/strings/writer/writer.h"

bool stock::scan_fail ( lines_scan& reader, const char* what ) {

	int32_t number = reader.document && reader.line < reader.document->lines.count ( ) ? reader.document->lines [ reader.line ].number : 0;

	reader.problem = writer ( ).add ( "line " ).number ( number ).add ( ": " ).add ( what ).take ( );

	return false;

}

bool stock::scan_more ( const lines_scan& reader ) {

	return reader.token < lines_tokens ( *reader.document, reader.line );

}

bool stock::scan_word ( lines_scan& reader, text& out ) {

	const lines_token* token = lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != lines_kind::WORD )
		return scan_fail ( reader, token ? "expected a name here" : "the line ends where a name was expected" );

	out = text ( lines_letters ( *reader.document, token ), token->text_size );
	reader.token++;

	return true;

}

bool stock::scan_file ( lines_scan& reader, text& out ) {

	const lines_token* token = lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != lines_kind::TEXT || token->text_size == 0 )
		return scan_fail ( reader, "a file in quotes is expected here" );

	out = text ( lines_letters ( *reader.document, token ), token->text_size );
	reader.token++;

	return true;

}

bool stock::scan_is ( const lines_scan& reader, const char* word ) {

	return lines_word_is ( *reader.document, reader.line, reader.token, word );

}

bool stock::scan_number ( lines_scan& reader, float least, float most, const char* what, float& out ) {

	const lines_token* token = lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != lines_kind::NUMBER || !( token->number >= least ) || !( token->number <= most ) )
		return scan_fail ( reader, what );

	out = static_cast < float > ( token->number );
	reader.token++;

	return true;

}

bool stock::scan_whole ( lines_scan& reader, int32_t least, int32_t most, const char* what, int32_t& out ) {

	const lines_token* token = lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != lines_kind::NUMBER || !token->whole || token->integer < least || token->integer > most )
		return scan_fail ( reader, what );

	out = static_cast < int32_t > ( token->integer );
	reader.token++;

	return true;

}