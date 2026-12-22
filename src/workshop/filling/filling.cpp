#include "workshop/filling/filling.h"
#include "stock/codecs/hex/hex.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

workshop::entity_filler::entity_filler ( document& into, uint64_t which ) : doc ( into ), id ( which ) {

}

workshop::entity_filler& workshop::entity_filler::set ( const char* path, const char* values ) {

	fine = fine && journal_set ( doc, id, path, values );

	return *this;

}

workshop::entity_filler& workshop::entity_filler::text ( const char* path, const stock::text& value ) {

	stock::writer quoted;

	stock::json_escape ( quoted, value.get ( ), value.size ( ) );

	return set ( path, quoted.get ( ) );

}

workshop::entity_filler& workshop::entity_filler::number ( const char* path, int64_t value ) {

	return set ( path, stock::writer ( ).number ( value ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::real ( const char* path, double value ) {

	return set ( path, stock::writer ( ).real ( value ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::real ( const char* path, float value ) {

	return set ( path, stock::writer ( ).real ( value ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::pair ( const char* path, double x, double y ) {

	return set ( path, stock::writer ( ).real ( x ).letter ( ' ' ).real ( y ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::pair ( const char* path, float x, float y ) {

	return set ( path, stock::writer ( ).real ( x ).letter ( ' ' ).real ( y ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::place ( const char* path, double x, double y, double z ) {

	return set ( path, stock::writer ( ).real ( x ).letter ( ' ' ).real ( y ).letter ( ' ' ).real ( z ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::place ( const char* path, const stock::vector3& value ) {

	return set ( path, stock::writer ( ).real ( value.x ).letter ( ' ' ).real ( value.y ).letter ( ' ' ).real ( value.z ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::link ( const char* path, uint64_t value ) {

	return set ( path, stock::writer ( ).letter ( '@' ).natural ( value ).get ( ) );

}

workshop::entity_filler& workshop::entity_filler::truth ( const char* path, bool value ) {

	return set ( path, value ? "true" : "false" );

}

workshop::entity_filler& workshop::entity_filler::bytes ( const char* path, const stock::list < uint8_t >& value ) {

	return text ( path, stock::hex_write ( value.data ( ), value.count ( ) ) );

}

workshop::entity_filler& workshop::entity_filler::under ( uint64_t parent, int32_t order ) {

	fine = fine && journal_move ( doc, id, parent, order );

	return *this;

}