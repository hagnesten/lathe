#include "content/fetching/distant/distant.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit content::distant_files content::distant_now;

content::distant_hold* content::distant_open ( const stock::text& address, const stock::atomic < int32_t >* stop, int64_t& size, stock::text& why ) {

	distant_hold* made = distant_begin ( address, stop, why );

	if ( !made || distant_wait ( *made, size, why ) )
		return made;

	distant_drop ( made );

	return nullptr;

}

content::distant_hold* content::distant_begin ( const stock::text& address, const stock::atomic < int32_t >* stop, stock::text& why ) {

	distant_file* found = nullptr;
	net::place place;

	if ( !web_read ( address, place, why ) )
		return nullptr;

	{

		os::lock_hold hold ( distant_now.lock );

		if ( !distant_now.list )
			distant_now.list = stock::create < stock::list < distant_file* > > ( stock::memory_tag::FILES );

		for ( distant_file* one : *distant_now.list )
			if ( one->address == address && !one->failed && one->stop.load ( ) == 0 )
				found = one;

		if ( !found ) {

			found = stock::create < distant_file > ( stock::memory_tag::FILES );
			found->address = address;
			distant_now.list->push ( found );

			if ( !found->thread.start ( distant_run, found, os::thread_settings { .name = "web file" } ) ) {

				found->failed = true;
				found->finished.store ( 1 );
				found->why = stock::text ( "no thread could be started to read it" );

			}

		}

		found->holders++;

	}

	distant_hold* made = stock::create < distant_hold > ( stock::memory_tag::FILES );

	made->of = found;
	made->stop = stop;

	return made;

}

bool content::distant_wait ( distant_hold& of, int64_t& size, stock::text& why ) {

	distant_file& from = *of.of;
	int64_t end = os::clock_now ( ) + DISTANT_PATIENCE;
	os::lock_hold hold ( from.lock );

	while ( from.size < 0 && !from.failed && os::clock_now ( ) < end && of.leaving.load ( ) == 0 && ( !of.stop || of.stop->load ( ) == 0 ) )
		from.arrived.wait ( from.lock, DISTANT_LOOK );

	size = from.size;
	why = size >= 0 ? stock::text ( ) : from.why.empty ( ) ? stock::text ( "the server does not answer" ) : from.why;

	return size >= 0;

}

double content::distant_speed ( distant_hold& of ) {

	os::lock_hold hold ( of.of->lock );

	if ( of.of->came < DISTANT_TELLING || of.of->spent <= 0 )
		return 0.0;

	double speed = static_cast < double > ( of.of->came ) * 1.0e9 / static_cast < double > ( of.of->spent );

	of.of->came = 0;
	of.of->spent = 0;

	return speed;

}

content::distant_block* content::distant_find ( distant_file& of, int64_t which ) {

	for ( distant_block& one : of.blocks )
		if ( one.which == which )
			return &one;

	return nullptr;

}

os::file_error content::distant_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	distant_hold& hold = *static_cast < distant_hold* > ( given );
	distant_file& of = *hold.of;
	uint8_t* out = static_cast < uint8_t* > ( into );
	int64_t end = os::clock_now ( ) + DISTANT_PATIENCE;
	os::lock_hold held ( of.lock );

	got = 0;

	while ( offset >= 0 && got < size && offset + got < of.size ) {

		int64_t which = ( offset + got ) / DISTANT_BLOCK;
		int64_t inside = ( offset + got ) % DISTANT_BLOCK;
		distant_block* from = distant_find ( of, which );
		distant_block* part = from ? from : of.coming.which == which && inside < of.coming.bytes.count ( ) ? &of.coming : nullptr;

		if ( part ) {

			int64_t count = stock::min < int64_t > ( size - got, part->bytes.count ( ) - inside );

			if ( count <= 0 )
				return os::file_error::FAILED;

			stock::bytes_copy ( out + got, part->bytes.data ( ) + inside, count );
			part->used = ++of.uses;
			got += count;
			end = os::clock_now ( ) + DISTANT_PATIENCE;

			if ( of.wanted < which || of.wanted > which + DISTANT_AHEAD ) {

				of.wanted = which;
				of.wake.set ( );

			}

			continue;

		}

		if ( of.failed || hold.leaving.load ( ) != 0 || ( hold.stop && hold.stop->load ( ) != 0 ) || os::clock_now ( ) >= end )
			return os::file_error::FAILED;

		if ( of.wanted != which ) {

			of.wanted = which;
			of.wake.set ( );

		}

		of.arrived.wait ( of.lock, DISTANT_LOOK );

	}

	return os::file_error::NONE;

}

void content::distant_leave ( distant_hold& of ) {

	of.leaving.store ( 1 );

}

void content::distant_drop ( void* given ) {

	distant_hold* hold = static_cast < distant_hold* > ( given );

	{

		os::lock_hold held ( distant_now.lock );

		hold->of->holders--;
		hold->of->left = os::clock_now ( );

	}

	stock::destroy ( hold );

}

void content::distant_end ( distant_file* of ) {

	of->stop.store ( 1 );
	of->wake.set ( );

	if ( of->thread.started ( ) )
		of->thread.join ( );

	stock::destroy ( of );

}

void content::distant_sweep ( int64_t now ) {

	os::lock_hold held ( distant_now.lock );

	for ( int32_t i = distant_now.list ? distant_now.list->count ( ) - 1 : -1; i >= 0; i-- ) {

		distant_file* one = ( *distant_now.list ) [ i ];

		if ( one->holders > 0 || now - one->left < DISTANT_IDLE )
			continue;

		one->stop.store ( 1 );
		one->wake.set ( );

		if ( one->finished.load ( ) == 0 )
			continue;

		distant_end ( one );
		distant_now.list->remove ( i );

	}

}

void content::distant_clear ( ) {

	os::lock_hold held ( distant_now.lock );

	for ( int32_t i = distant_now.list ? distant_now.list->count ( ) - 1 : -1; i >= 0; i-- ) {

		if ( ( *distant_now.list ) [ i ]->holders > 0 )
			continue;

		distant_end ( ( *distant_now.list ) [ i ] );
		distant_now.list->remove ( i );

	}

	if ( !distant_now.list || !distant_now.list->empty ( ) )
		return;

	stock::destroy ( distant_now.list );
	distant_now.list = nullptr;

}

int64_t content::distant_next ( const distant_file& of ) {

	int64_t last = of.size < 0 ? 0 : ( of.size - 1 ) / DISTANT_BLOCK;

	for ( int64_t which = of.wanted; which <= stock::min ( of.wanted + DISTANT_AHEAD, last ); which++ ) {

		bool here = false;

		for ( const distant_block& one : of.blocks )
			here = here || one.which == which;

		if ( !here )
			return which;

	}

	return -1;

}

void content::distant_run ( void* given ) {

	distant_file& of = *static_cast < distant_file* > ( given );
	web_sink sink { &of, distant_start, distant_take };

	while ( of.stop.load ( ) == 0 ) {

		int64_t next = -1;
		int64_t from = 0;

		{

			os::lock_hold hold ( of.lock );

			if ( of.unsized ) {

				of.unsized = false;
				of.blocks.clear ( );

			}

			next = of.size == 0 ? -1 : distant_next ( of );

			if ( !of.ranges || of.coming.which != next )
				of.coming.bytes.clear ( );

			of.asked = stock::max ( next, 0ll ) * DISTANT_BLOCK + of.coming.bytes.count ( );
			from = of.asked;
		}

		if ( next < 0 ) {

			of.wake.wait ( );

			continue;

		}

		stock::text why;
		web_said said = web_get ( of.address, from, sink, &of.stop, why );

		if ( said == web_said::STOPPED || said == web_said::FULL )
			continue;

		bool again = said != web_said::REFUSED && ++of.tries < DISTANT_TRIES;

		if ( said == web_said::FINE ) {

			os::lock_hold hold ( of.lock );

			distant_whole ( of );
			again = again || of.size == 0 || distant_next ( of ) != next;
			why = again ? why : stock::text ( "the server ends it early" );

		}

		if ( again ) {

			for ( int64_t rest = 0; of.tries > 1 && rest < DISTANT_REST && of.stop.load ( ) == 0; rest += DISTANT_LOOK )
				os::clock_rest ( DISTANT_LOOK );

			continue;

		}

		os::lock_hold hold ( of.lock );

		of.why = why;
		of.failed = true;
		of.arrived.wake_all ( );

		break;

	}

	of.finished.store ( 1 );

}

bool content::distant_start ( void* given, int64_t from, int64_t size ) {

	distant_file& of = *static_cast < distant_file* > ( given );
	os::lock_hold hold ( of.lock );

	of.beat = os::clock_now ( );

	if ( size < 0 && from == 0 && of.size < 0 ) {

		of.unsized = true;
		of.ranges = false;
		of.at = 0;
		of.coming.which = 0;
		of.coming.bytes.clear ( );

		return true;

	}

	if ( size < 0 || ( from != of.asked && from != 0 ) || ( of.size >= 0 && size != of.size ) ) {

		of.why = stock::text ( size < 0 ? "the server does not say how long it is" : of.size >= 0 && size != of.size ? "it changed on the server while it was read" : "the server sent another part than the one asked for" );
		of.failed = true;
		of.stop.store ( 1 );
		of.arrived.wake_all ( );

		return false;

	}

	of.size = size;
	of.ranges = from == of.asked;
	of.at = from;
	of.coming.which = from / DISTANT_BLOCK;

	if ( !of.ranges || from == 0 )
		of.coming.bytes.clear ( );

	of.arrived.wake_all ( );

	return true;

}

bool content::distant_take ( void* given, const uint8_t* bytes, int32_t size ) {

	distant_file& of = *static_cast < distant_file* > ( given );

	{

		os::lock_hold hold ( of.lock );

		of.spent += os::clock_now ( ) - of.beat;
		of.came += size;

	}

	bool more = distant_pour ( of, bytes, size );
	os::lock_hold hold ( of.lock );

	of.beat = os::clock_now ( );

	return more;

}

void content::distant_whole ( distant_file& of ) {

	if ( !of.unsized )
		return;

	if ( !of.coming.bytes.empty ( ) ) {

		of.blocks.push ( distant_block ( ) );
		of.blocks.back ( ).which = of.coming.which;
		stock::swap ( of.blocks.back ( ).bytes, of.coming.bytes );

	}

	of.unsized = false;
	of.size = of.at;
	of.arrived.wake_all ( );

}

bool content::distant_pour ( distant_file& of, const uint8_t* bytes, int32_t size ) {

	while ( size > 0 && of.stop.load ( ) == 0 ) {

		{

			os::lock_hold hold ( of.lock );
			int32_t part = stock::min ( size, DISTANT_BLOCK - of.coming.bytes.count ( ) );

			if ( !of.unsized && of.at + part > of.size )
				return false;

			if ( of.unsized && of.at + part > static_cast < int64_t > ( DISTANT_BLOCK ) * DISTANT_BLOCKS_MOST ) {

				of.why = stock::text ( "the server does not say how long it is, and it is larger than 64 MB" );
				of.failed = true;
				of.stop.store ( 1 );
				of.arrived.wake_all ( );

				return false;

			}

			of.coming.bytes.add ( bytes, part );
			of.at += part;
			of.tries = of.ranges ? 0 : of.tries;
			bytes += part;
			size -= part;
			of.arrived.wake_all ( );

			if ( of.coming.bytes.count ( ) < DISTANT_BLOCK && ( of.unsized || of.at < of.size ) ) {

				if ( !of.unsized && distant_far ( of ) )
					return false;

				continue;

			}

		}

		if ( !distant_keep ( of ) )
			return false;

	}

	return of.stop.load ( ) == 0;

}

bool content::distant_far ( const distant_file& of ) {

	int64_t next = distant_next ( of );
	int64_t here = of.coming.which;

	return next >= 0 && ( next < here || ( of.ranges && next > here + DISTANT_NEAR ) );

}

bool content::distant_keep ( distant_file& of ) {

	{

		os::lock_hold hold ( of.lock );
		int64_t which = of.coming.which;
		distant_block* into = distant_find ( of, which );

		of.tries = into ? of.tries : 0;

		if ( !into && of.blocks.count ( ) < DISTANT_BLOCKS_MOST ) {

			of.blocks.push ( distant_block ( ) );
			into = &of.blocks.back ( );

		}

		if ( !into ) {

			into = &of.blocks [ 0 ];

			for ( distant_block& one : of.blocks )
				if ( one.used < into->used )
					into = &one;

		}

		into->used = ++of.uses;
		into->which = which;
		stock::swap ( into->bytes, of.coming.bytes );
		of.coming.bytes.clear ( );
		of.coming.which = which + 1;
		of.arrived.wake_all ( );

		if ( of.unsized || of.at >= of.size )
			return true;

	}

	while ( of.stop.load ( ) == 0 ) {

		{

			os::lock_hold hold ( of.lock );

			if ( distant_far ( of ) )
				return false;

			if ( distant_next ( of ) >= 0 )
				return true;

		}

		of.wake.wait ( );

	}

	return false;

}