#include "gpu/keeping/keeping.h"
#include "gpu/pipelines/pipelines.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/crc/crc.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

bool gpu::keeping_path ( const char* program, stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( program, settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, GPU_KEEPING_FILE );

	return true;

}

bool gpu::keeping_read ( const stock::text& path, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > file;
	keeping_head head;

	out.clear ( );

	if ( os::file_load ( path, file ) != os::file_error::NONE || file.count ( ) < static_cast < int32_t > ( sizeof ( head ) ) )
		return false;

	stock::bytes_copy ( &head, file.data ( ), sizeof ( head ) );

	const uint8_t* kept = file.data ( ) + sizeof ( head );

	if ( head.mark != GPU_KEEPING_MARK || head.version != GPU_KEEPING_VERSION || head.bytes != file.count ( ) - static_cast < int32_t > ( sizeof ( head ) ) || head.sum != stock::crc32 ( kept, head.bytes ) )
		return false;

	out.add ( kept, head.bytes );

	return true;

}

bool gpu::keeping_write ( device on, const stock::text& path ) {

	stock::list < uint8_t > kept;
	stock::list < uint8_t > file;
	keeping_head head;

	if ( !pipelines_copy ( on, kept ) || !os::folder_ready ( stock::path_parent ( path ) ) )
		return false;

	head.bytes = kept.count ( );
	head.sum = stock::crc32 ( kept.data ( ), head.bytes );
	file.add ( reinterpret_cast < const uint8_t* > ( &head ), sizeof ( head ) );
	file.add ( kept.data ( ), kept.count ( ) );

	return os::file_replace ( path, file ) == os::file_error::NONE;

}