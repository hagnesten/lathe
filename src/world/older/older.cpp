#include "world/older/older.h"

void world::older_mend ( const type_record& record, int32_t version, older_ask ask, const void* self, void* cell ) {

	if ( !record.upgrade || version >= record.version || !cell )
		return;

	lathe::older from;

	from.version = version;
	from.ask = ask;
	from.self = self;
	record.upgrade ( from, cell );

}

double world::older_ask_lines ( const void* self, const char* field, int32_t index, bool* has ) {

	const older_lines& from = *static_cast < const older_lines* > ( self );
	double value = 0.0;

	for ( const older_line& one : from.lines ) {

		if ( !( one.name == field ) || index < 0 || index >= one.count )
			continue;

		bool found = older_number ( *from.document, stock::lines_token_at ( *from.document, one.line, one.first + index ), value );

		if ( has )
			*has = found;

		return value;

	}

	if ( has )
		*has = false;

	return 0.0;

}

bool world::older_number ( const stock::lines_document& document, const stock::lines_token* token, double& out ) {

	const char* word = token && token->kind == stock::lines_kind::WORD ? stock::lines_letters ( document, token ) : "";

	if ( token && token->kind == stock::lines_kind::NUMBER ) {

		out = token->whole ? static_cast < double > ( token->integer ) : token->number;

		return true;

	}

	out = stock::equal ( word, "true" ) ? 1.0 : 0.0;

	return stock::equal ( word, "true" ) || stock::equal ( word, "false" );

}