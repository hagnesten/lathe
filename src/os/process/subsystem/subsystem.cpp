#include "os/process/subsystem/subsystem.h"
#include "os/files/files/files.h"
#include "stock/containers/list/list.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool os::subsystem_set ( const stock::text& path, bool windowed, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( file_load ( path, bytes ) != file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	uint32_t header = 0;

	if ( bytes.count ( ) > SUBSYSTEM_HEADER_AT + 4 )
		stock::bytes_copy ( &header, bytes.data ( ) + SUBSYSTEM_HEADER_AT, 4 );

	int64_t field = static_cast < int64_t > ( header ) + SUBSYSTEM_FIELD;

	if ( bytes.count ( ) < 2 || bytes [ 0 ] != 'M' || bytes [ 1 ] != 'Z' || field + 2 > bytes.count ( ) || bytes [ header ] != 'P' || bytes [ header + 1 ] != 'E' || bytes [ header + 2 ] != 0 || bytes [ header + 3 ] != 0 ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( " is not a Windows program" ).get ( ) );

		return false;

	}

	uint16_t value = static_cast < uint16_t > ( windowed ? SUBSYSTEM_WINDOWED : SUBSYSTEM_CONSOLE );

	stock::bytes_copy ( bytes.data ( ) + field, &value, 2 );

	if ( file_replace ( path, bytes.data ( ), bytes.count ( ) ) != file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

int32_t os::subsystem_of ( const stock::text& path ) {

	stock::list < uint8_t > bytes;
	uint32_t header = 0;
	uint16_t value = 0;

	if ( file_load ( path, bytes ) != file_error::NONE || bytes.count ( ) <= SUBSYSTEM_HEADER_AT + 4 )
		return 0;

	stock::bytes_copy ( &header, bytes.data ( ) + SUBSYSTEM_HEADER_AT, 4 );

	if ( static_cast < int64_t > ( header ) + SUBSYSTEM_FIELD + 2 > bytes.count ( ) )
		return 0;

	stock::bytes_copy ( &value, bytes.data ( ) + header + SUBSYSTEM_FIELD, 2 );

	return value;

}