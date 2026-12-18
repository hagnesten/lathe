#include "fonts/file/kern/kern.h"

int32_t fonts::kern_pair ( const view& pairs, int64_t count, uint32_t left, uint32_t right, bool& found ) {

	uint32_t wanted = ( left << 16 ) | right;
	int64_t low = 0;
	int64_t high = count - 1;

	found = false;

	while ( low <= high ) {

		int64_t middle = ( low + high ) / 2;
		uint32_t here = pairs.u32 ( middle * 6 );

		if ( here < wanted ) {

			low = middle + 1;

		} else if ( here > wanted ) {

			high = middle - 1;

		} else {

			found = true;

			return pairs.i16 ( middle * 6 + 4 );

		}

	}

	return 0;

}

int32_t fonts::kern_value ( const view& table, uint32_t left, uint32_t right ) {

	bool apple = table.u32 ( 0 ) == 0x00010000u;
	int64_t tables = apple ? table.u32 ( 4 ) : table.u16 ( 2 );
	int64_t at = apple ? 8 : 4;
	int32_t total = 0;

	if ( !apple && table.u16 ( 0 ) != 0 )
		return 0;

	for ( int64_t i = 0; i < tables && i < KERN_TABLES_MOST; i++ ) {

		int64_t length = 0;
		int32_t format = 0;
		bool usable = false;
		bool replace = false;
		int64_t data = 0;

		if ( apple ) {

			if ( !table.holds ( at, 8 ) )
				break;

			uint32_t coverage = table.u16 ( at + 4 );

			length = table.u32 ( at );
			format = coverage & 0xFF;
			usable = ( coverage & ( KERN_APPLE_VERTICAL | KERN_APPLE_CROSS | KERN_APPLE_VARIATION ) << 8 ) == 0;
			data = at + 8;

		} else {

			if ( !table.holds ( at, 6 ) )
				break;

			uint32_t coverage = table.u16 ( at + 4 );

			length = table.u16 ( at + 2 );
			format = coverage >> 8;
			usable = ( coverage & ( KERN_HORIZONTAL | KERN_MINIMUM | KERN_CROSS ) ) == KERN_HORIZONTAL;
			replace = ( coverage & KERN_OVERRIDE ) != 0;
			data = at + 6;

			if ( format == 0 )
				length = 14 + static_cast < int64_t > ( table.u16 ( data ) ) * 6;

		}

		if ( length < 6 )
			break;

		if ( format == 0 && usable ) {

			int64_t count = table.u16 ( data );
			view pairs = table.part ( data + 8, count * 6 );
			bool found = false;

			if ( !pairs.empty ( ) ) {

				int32_t value = kern_pair ( pairs, count, left, right, found );

				if ( found )
					total = replace ? value : total + value;

			}

		}

		at += length;

	}

	return total;

}