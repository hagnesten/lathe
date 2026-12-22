#include "content/cooking/noting/noting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

constinit content::noted_files content::noting_now;

const char* content::noting_name ( noted_how how ) {

	const char* names [ 4 ] = { "made", "from the cache", "from the shared cache", "failed" };

	return names [ static_cast < int32_t > ( how ) ];

}

void content::noting_add ( const noted_file& one ) {

	os::write_hold hold ( noting_now.lock );

	if ( !noting_now.list )
		noting_now.list = stock::create < stock::list < noted_file > > ( stock::memory_tag::ASSETS );

	if ( noting_now.list->count ( ) < NOTING_MOST )
		noting_now.list->push ( one );
	else
		( *noting_now.list ) [ static_cast < int32_t > ( noting_now.count % NOTING_MOST ) ] = one;

	noting_now.count++;

}

int64_t content::noting_since ( int64_t from, stock::list < noted_file >& out ) {

	os::read_hold hold ( noting_now.lock );

	out.clear ( );

	for ( int64_t i = stock::max ( from, noting_now.count - NOTING_MOST ); noting_now.list && i < noting_now.count; i++ )
		if ( i >= 0 )
			out.push ( ( *noting_now.list ) [ static_cast < int32_t > ( i % NOTING_MOST ) ] );

	return noting_now.count;

}

void content::noting_clear ( ) {

	os::write_hold hold ( noting_now.lock );

	stock::destroy ( noting_now.list );
	noting_now.list = nullptr;
	noting_now.count = 0;

}

stock::text content::noting_line ( const noted_file& one, const stock::text& shown ) {

	stock::writer out;

	out.add ( shown ).add ( ": " ).add ( noting_name ( one.how ) ).add ( " in " ).fixed ( static_cast < double > ( one.took ) / 1.0e6, 1 ).add ( " ms, " ).bytes ( one.from );

	if ( one.how != noted_how::FAILED && one.to > 0 )
		out.add ( " to " ).bytes ( one.to );

	if ( !one.words.empty ( ) )
		out.add ( ", " ).add ( one.words );

	return out.take ( );

}