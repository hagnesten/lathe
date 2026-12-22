#include "content/naming/naming.h"
#include "image/decoding/decoding.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::naming_look ( const void* given, const stock::text& value, stock::text& id, stock::text& now ) {

	const asset_database& base = *static_cast < const asset_database* > ( given );
	stock::text file;
	stock::text part;
	asset_id key;

	image::decoding_split ( value, file, part );

	const asset_record* kept = ids_read ( id.get ( ), id.size ( ), key ) ? database_find ( base, key ) : nullptr;

	if ( kept && !( kept == database_at ( base, stock::path_join ( base.root, file ) ) ) ) {

		now = stock::text ( stock::writer ( ).add ( naming_value ( base, *kept ) ).add ( value.part ( file.size ( ), value.size ( ) - file.size ( ) ) ).get ( ) );

		return true;

	}

	if ( !kept )
		kept = database_at ( base, stock::path_join ( base.root, file ) );

	if ( !kept )
		return !id.empty ( );

	id = ids_text ( kept->id );

	return true;

}

stock::text content::naming_value ( const asset_database& base, const asset_record& record ) {

	int32_t skipped = base.root.empty ( ) ? 0 : base.root.size ( ) + 1;

	return record.path.part ( skipped, record.path.size ( ) - skipped );

}