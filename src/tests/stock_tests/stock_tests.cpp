#include "tests/stock_tests/stock_tests.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/calendar/dates/dates.h"
#include "stock/numbers/reckoning/reckoning.h"
#include "stock/math/scalar/scalar.h"
#include "os/process/arguments/arguments.h"

tests::counted::counted ( int32_t* tally, int32_t held ) : alive ( tally ), value ( held ) {

	( *alive )++;

}

tests::counted::counted ( const counted& other ) : alive ( other.alive ), value ( other.value ) {

	( *alive )++;

}

tests::counted::counted ( counted&& other ) : alive ( other.alive ), value ( other.value ) {

	( *alive )++;
	other.value = -1;

}

tests::counted::~counted ( ) {

	( *alive )--;

}

tests::counted& tests::counted::operator = ( const counted& other ) {

	value = other.value;

	return *this;

}

tests::counted& tests::counted::operator = ( counted&& other ) {

	value = other.value;
	other.value = -1;

	return *this;

}

void tests::bytes_copy_fill_and_compare ( check& report ) {

	uint8_t from [ 67 ];
	uint8_t to [ 67 ];

	for ( int32_t i = 0; i < 67; i++ )
		from [ i ] = static_cast < uint8_t > ( i * 7 + 3 );

	for ( int32_t size = 0; size <= 67; size++ ) {

		stock::bytes_fill ( to, 0xEE, 67 );
		stock::bytes_copy ( to, from, size );

		bool copied = stock::bytes_equal ( to, from, size );
		bool kept = true;

		for ( int32_t i = size; i < 67; i++ )
			kept = kept && to [ i ] == 0xEE;

		if ( !copied || !kept ) {

			report.same ( size, -1, "copy wrote the wrong bytes at size" );

			return;

		}

	}

	stock::bytes_copy ( to, from, 67 );
	to [ 40 ]++;
	report.same ( stock::bytes_compare ( from, to, 67 ), -1, "smaller byte sorts first" );
	report.same ( stock::bytes_compare ( to, from, 67 ), 1, "larger byte sorts last" );
	report.same ( stock::bytes_compare ( to, from, 40 ), 0, "equal before the change" );
	stock::bytes_zero ( to, 67 );

	int32_t sum = 0;

	for ( int32_t i = 0; i < 67; i++ )
		sum += to [ i ];

	report.same ( sum, 0, "zero clears every byte" );

}

void tests::bytes_move_handles_overlap ( check& report ) {

	uint8_t line [ 64 ];

	for ( int32_t i = 0; i < 64; i++ )
		line [ i ] = static_cast < uint8_t > ( i );

	stock::bytes_move ( line + 5, line, 40 );

	bool forward = true;

	for ( int32_t i = 0; i < 40; i++ )
		forward = forward && line [ 5 + i ] == i;

	report.expect ( forward, "moving up keeps the bytes" );

	for ( int32_t i = 0; i < 64; i++ )
		line [ i ] = static_cast < uint8_t > ( i );

	stock::bytes_move ( line, line + 5, 40 );

	bool backward = true;

	for ( int32_t i = 0; i < 40; i++ )
		backward = backward && line [ i ] == i + 5;

	report.expect ( backward, "moving down keeps the bytes" );

}

void tests::memory_slots_cover_every_size ( check& report ) {

	int64_t worst = 0;

	for ( int64_t total = 1; total <= MEMORY_SLOT_MOST; total++ ) {

		int32_t slot = stock::memory_slot_for ( total );
		int64_t room = stock::memory_slot_size ( slot );

		if ( slot < 0 || slot >= MEMORY_SLOT_COUNT || room < total || ( slot > 0 && stock::memory_slot_size ( slot - 1 ) >= total ) ) {

			report.same ( total, -1, "wrong slot for size" );

			return;

		}

		if ( total > 128 && ( room - total ) * 100 / total > worst )
			worst = ( room - total ) * 100 / total;

	}

	report.same ( stock::memory_slot_size ( MEMORY_SLOT_COUNT - 1 ), MEMORY_SLOT_MOST, "last slot is the largest small block" );
	report.expect ( worst <= 25, "no slot wastes more than a quarter" );

}

void tests::memory_blocks_keep_their_bytes ( check& report ) {

	stock::list < uint8_t* > blocks;
	stock::list < int32_t > sizes;
	uint32_t seed = 12345;

	for ( int32_t i = 0; i < 600; i++ ) {

		seed = seed * 1664525u + 1013904223u;

		int32_t size = i % 50 == 49 ? 70000 + static_cast < int32_t > ( seed % 200000 ) : static_cast < int32_t > ( seed % 3000 );
		uint8_t* block = static_cast < uint8_t* > ( stock::allocate ( size, stock::memory_tag::TESTS ) );

		if ( !block || ( reinterpret_cast < uintptr_t > ( block ) & 15 ) != 0 || stock::block_room ( block ) < size ) {

			report.expect ( false, "a block came back missing, misaligned or short" );
			stock::release ( block );

			break;

		}

		stock::bytes_fill ( block, static_cast < uint8_t > ( i ), size );
		blocks.push ( block );
		sizes.push ( size );

	}

	bool intact = true;

	for ( int32_t i = 0; i < blocks.count ( ); i++ )
		for ( int32_t k = 0; k < sizes [ i ]; k += 97 )
			intact = intact && blocks [ i ] [ k ] == static_cast < uint8_t > ( i );

	report.expect ( intact, "blocks do not overlap" );

	uint8_t* grown = static_cast < uint8_t* > ( stock::allocate ( 100, stock::memory_tag::TESTS ) );

	for ( int32_t i = 0; i < 100; i++ )
		grown [ i ] = static_cast < uint8_t > ( i );

	grown = static_cast < uint8_t* > ( stock::reallocate ( grown, 90000 ) );

	bool carried = grown != nullptr;

	for ( int32_t i = 0; carried && i < 100; i++ )
		carried = grown [ i ] == i;

	report.expect ( carried, "growing a block carries its bytes" );
	stock::release ( grown );

	for ( uint8_t* each : blocks )
		stock::release ( each );

	void* first = stock::allocate ( 200, stock::memory_tag::TESTS );

	stock::release ( first );

	void* second = stock::allocate ( 200, stock::memory_tag::TESTS );

	report.expect ( first == second, "a freed block is used again" );
	stock::release ( second );

}

void tests::memory_counts_follow_use ( check& report ) {

	stock::memory_use before = stock::memory_used ( stock::memory_tag::TESTS );
	void* one = stock::allocate ( 1000, stock::memory_tag::TESTS );
	void* two = stock::allocate ( 500000, stock::memory_tag::TESTS );
	stock::memory_use during = stock::memory_used ( stock::memory_tag::TESTS );

	report.same ( during.bytes - before.bytes, 501000, "bytes counted while held" );
	report.same ( during.blocks - before.blocks, 2, "blocks counted while held" );
	report.expect ( during.most_bytes >= during.bytes, "the high mark is at least the current use" );
	one = stock::reallocate ( one, 400 );
	report.same ( stock::memory_used ( stock::memory_tag::TESTS ).bytes - before.bytes, 500400, "shrinking is counted" );
	stock::release ( one );
	stock::release ( two );

	stock::memory_use after = stock::memory_used ( stock::memory_tag::TESTS );

	report.same ( after.bytes, before.bytes, "bytes return to where they began" );
	report.same ( after.blocks, before.blocks, "blocks return to where they began" );

}

void tests::list_grows_and_keeps_order ( check& report ) {

	stock::list < int32_t > numbers;

	for ( int32_t i = 0; i < 10000; i++ )
		numbers.push ( i * 3 );

	bool ordered = numbers.count ( ) == 10000;

	for ( int32_t i = 0; ordered && i < 10000; i++ )
		ordered = numbers [ i ] == i * 3;

	report.expect ( ordered, "ten thousand pushes keep their order" );

	stock::list < int32_t > copy = numbers;
	stock::list < int32_t > taken = stock::move ( numbers );

	report.same ( copy.count ( ), 10000, "a copy has every item" );
	report.same ( taken.count ( ), 10000, "a moved list has every item" );
	report.same ( numbers.count ( ), 0, "the moved-from list is empty" );
	report.expect ( copy.data ( ) != taken.data ( ), "a copy owns its own items" );
	copy [ 5 ] = -1;
	report.same ( taken [ 5 ], 15, "changing the copy leaves the original" );
	report.same ( taken.find ( 300 ), 100, "find gives the index" );
	report.same ( taken.find ( 301 ), -1, "find gives -1 for a missing value" );
	taken.resize ( 4 );
	taken.push ( taken [ 0 ] + 7 );
	report.same ( taken.count ( ), 5, "resize then push" );
	report.same ( taken.back ( ), 7, "pushing a value read from the list itself" );

	int32_t sum = 0;

	for ( int32_t each : taken )
		sum += each;

	report.same ( sum, 0 + 3 + 6 + 9 + 7, "range loop visits every item" );

}

void tests::list_inserts_and_removes ( check& report ) {

	stock::list < int32_t > numbers;

	for ( int32_t i = 0; i < 6; i++ )
		numbers.push ( i );

	numbers.insert ( 0, 100 );
	numbers.insert ( 3, 200 );
	numbers.insert ( numbers.count ( ), 300 );

	const int32_t wanted [ 9 ] = { 100, 0, 1, 200, 2, 3, 4, 5, 300 };
	bool placed = numbers.count ( ) == 9;

	for ( int32_t i = 0; placed && i < 9; i++ )
		placed = numbers [ i ] == wanted [ i ];

	report.expect ( placed, "insert at the front, middle and end" );
	numbers.remove ( 3 );
	numbers.remove ( 0 );
	report.same ( numbers [ 0 ], 0, "remove keeps the order" );
	report.same ( numbers [ 2 ], 2, "remove closes the gap" );
	numbers.remove_fast ( 0 );
	report.same ( numbers [ 0 ], 300, "fast remove moves the last item in" );
	report.same ( numbers.count ( ), 6, "three removed" );

}

void tests::list_sorts_stably ( check& report ) {

	stock::list < uint32_t > items;
	uint32_t state = 12345u;

	for ( int32_t i = 0; i < 1000; i++ ) {

		state = state * 1664525u + 1013904223u;
		items.push ( ( ( state >> 16 ) % 37u ) << 16 | static_cast < uint32_t > ( i ) );

	}

	stock::sort_stable ( items, [ ] ( uint32_t a, uint32_t b ) { return ( a >> 16 ) < ( b >> 16 ); } );

	bool ordered = true;

	for ( int32_t i = 1; i < items.count ( ); i++ )
		ordered = ordered && ( ( items [ i - 1 ] >> 16 ) < ( items [ i ] >> 16 ) || ( ( items [ i - 1 ] >> 16 ) == ( items [ i ] >> 16 ) && ( items [ i - 1 ] & 0xFFFFu ) < ( items [ i ] & 0xFFFFu ) ) );

	report.expect ( ordered, "1000 items with 37 keys come out ordered by key, and equal keys keep their first order" );
	report.same ( items.count ( ), 1000, "nothing is lost" );

	stock::list < uint32_t > small;

	small.push ( 3 );
	small.push ( 1 );
	stock::sort_stable ( small, [ ] ( uint32_t a, uint32_t b ) { return a < b; } );
	report.expect ( small [ 0 ] == 1 && small [ 1 ] == 3, "two items swap" );

	const uint32_t values_in_order [ 4 ] = { 1, 1, 1, 3 };
	const uint32_t limits [ 5 ] = { 0, 1, 2, 3, 4 };
	const int32_t below [ 5 ] = { 0, 0, 3, 3, 4 };

	small.clear ( );
	report.same ( stock::count_below ( small, [ ] ( uint32_t ) { return true; } ), 0, "an empty list has nothing below any limit" );

	for ( uint32_t value : values_in_order )
		small.push ( value );

	for ( int32_t i = 0; i < 5; i++ )
		report.same ( stock::count_below ( small, [ & ] ( uint32_t value ) { return value < limits [ i ]; } ), below [ i ], "a sorted list counts what lies below a limit, repeats included" );

	stock::list < uint64_t > keys;
	stock::list < int32_t > values;

	for ( int32_t i = 0; i < 5000; i++ ) {

		state = state * 1664525u + 1013904223u;
		keys.push ( static_cast < uint64_t > ( state % 97u ) << ( ( i % 4 ) * 16 ) );
		values.push ( i );

	}

	stock::list < uint64_t > before = keys;

	stock::sort_by_keys ( keys, values );

	bool keyed = stock::keys_in_order ( keys );

	for ( int32_t i = 0; i < keys.count ( ); i++ )
		keyed = keyed && before [ values [ i ] ] == keys [ i ] && ( i == 0 || keys [ i ] != keys [ i - 1 ] || values [ i ] > values [ i - 1 ] );

	report.expect ( keyed, "the radix sort orders 64-bit keys in every 16-bit digit, carries the values along and keeps equal keys in order" );

	bool placed = true;

	for ( int32_t count = 0; count < 200; count++ ) {

		stock::list < uint32_t > numbers;
		uint32_t sum = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			state = state * 1664525u + 1013904223u;
			numbers.push ( ( state >> 8 ) % 150u );
			sum += numbers [ i ];

		}

		stock::sort_in_place ( numbers, [ ] ( uint32_t a, uint32_t b ) { return a < b; } );

		for ( int32_t i = 0; i < count; i++ ) {

			sum -= numbers [ i ];
			placed = placed && ( i == 0 || numbers [ i - 1 ] <= numbers [ i ] );

		}

		placed = placed && sum == 0;

	}

	report.expect ( placed, "and the sort that needs no other memory orders lists of every length up to 200" );

}

void tests::list_runs_constructors_and_destructors ( check& report ) {

	int32_t alive = 0;

	{

		stock::list < counted > things;

		for ( int32_t i = 0; i < 100; i++ )
			things.emplace ( &alive, i );

		report.same ( alive, 100, "one object per item after growing" );

		stock::list < counted > copy = things;

		report.same ( alive, 200, "copying constructs every item" );
		things.remove ( 10 );
		things.remove_fast ( 0 );
		things.pop ( );
		things.insert ( 5, counted ( &alive, 555 ) );
		report.same ( alive, 198, "removes and inserts keep the count right" );
		report.same ( things [ 5 ].value, 555, "insert placed the value" );
		report.same ( things [ 0 ].value, 99, "fast remove moved the last one" );
		copy.clear ( );
		report.same ( alive, 98, "clear destroys every item" );
		things.cut ( 3 );
		report.same ( alive, 3, "cutting destroys the tail" );

	}

	report.same ( alive, 0, "the destructor destroys what is left" );

}

void tests::text_compares_and_searches ( check& report ) {

	stock::text empty;
	stock::text name ( "timeline.scene" );
	stock::text copy = name;
	stock::text part = name.part ( 9, 5 );

	report.same ( empty.size ( ), 0, "empty text has no size" );
	report.same ( empty, "", "empty text reads as an empty string" );
	report.same ( name.size ( ), 14, "size counts bytes" );
	report.expect ( name == copy && !( name != copy ), "copies compare equal" );
	report.expect ( name.get ( ) != copy.get ( ), "copies own their own letters" );
	report.same ( part, "scene", "part takes a range" );
	report.same ( name.part ( 9, 500 ), "scene", "part clamps the amount" );
	report.same ( name.part ( 50, 5 ), "", "part clamps the start" );
	report.expect ( name.starts ( "time" ) && !name.starts ( "line" ), "starts" );
	report.expect ( name.ends ( ".scene" ) && !name.ends ( ".scen" ), "ends" );
	report.same ( name.find ( "line" ), 4, "find a part" );
	report.same ( name.find ( "e", 5 ), 7, "find from an index" );
	report.same ( name.find ( "x" ), -1, "find a missing part" );
	report.same ( name.find_last ( 'e' ), 13, "find the last letter" );
	report.expect ( stock::text ( "abc" ) < stock::text ( "abd" ) && stock::text ( "ab" ) < stock::text ( "abc" ) && !( stock::text ( "b" ) < stock::text ( "abc" ) ), "ordering is by bytes then length" );
	name = name.part ( 0, 8 );
	report.same ( name, "timeline", "assigning a part of itself" );
	copy = stock::move ( name );
	report.same ( copy, "timeline", "move assignment carries the letters" );
	report.same ( name.size ( ), 0, "the moved-from text is empty" );
	report.expect ( stock::equal ( "a", "a" ) && !stock::equal ( "a", "ab" ) && stock::starts ( "abc", "ab" ) && !stock::starts ( "ab", "abc" ), "plain string helpers" );
	report.expect ( stock::lower ( 'Q' ) == 'q' && stock::upper ( 'q' ) == 'Q' && stock::lower ( '1' ) == '1', "case helpers touch only letters" );

}

void tests::utf8_reads_and_writes_every_length ( check& report ) {

	const uint32_t codes [ 8 ] = { 0x41, 0x7F, 0x80, 0x7FF, 0x800, 0xFFFF, 0x10000, 0x10FFFF };
	const int32_t sizes [ 8 ] = { 1, 1, 2, 2, 3, 3, 4, 4 };

	for ( int32_t i = 0; i < 8; i++ ) {

		char bytes [ 4 ];
		uint32_t read = 0;
		int32_t written = stock::utf8_write ( codes [ i ], bytes );
		int32_t taken = stock::utf8_read ( bytes, written, read );

		report.same ( written, sizes [ i ], "bytes written for a code point" );
		report.same ( taken, sizes [ i ], "bytes read for a code point" );
		report.same ( read, codes [ i ], "the code point comes back" );

	}

	const char* mixed = "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80z";

	report.same ( stock::utf8_count ( mixed, stock::length ( mixed ) ), 5, "counting code points" );
	report.expect ( stock::utf8_valid ( mixed, stock::length ( mixed ) ), "well-formed text is valid" );

	char bytes [ 4 ];

	report.same ( stock::utf8_write ( 0xD800, bytes ), 3, "a surrogate is written as the replacement" );
	report.expect ( static_cast < uint8_t > ( bytes [ 0 ] ) == 0xEF && static_cast < uint8_t > ( bytes [ 1 ] ) == 0xBF && static_cast < uint8_t > ( bytes [ 2 ] ) == 0xBD, "the replacement bytes" );
	report.expect ( stock::utf8_valid ( bytes, 3 ), "a real replacement character is valid" );
	report.same ( stock::utf8_mended ( "a\xFFz\xC3\xA9\xC3", 6 ), "a\xEF\xBF\xBDz\xC3\xA9\xEF\xBF\xBD", "bad bytes are replaced and the rest stays" );

}

void tests::utf8_rejects_bad_bytes ( check& report ) {

	const char* bad [ 9 ] = { "\x80", "\xC0\xAF", "\xC1\xBF", "\xE0\x80\xAF", "\xED\xA0\x80", "\xF0\x80\x80\xAF", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xE2\x82" };

	for ( int32_t i = 0; i < 9; i++ ) {

		uint32_t code = 0;
		int32_t taken = stock::utf8_read ( bad [ i ], stock::length ( bad [ i ] ), code );

		report.same ( code, UTF_REPLACEMENT, "bad bytes read as the replacement" );
		report.same ( taken, 1, "bad bytes are skipped one at a time" );
		report.expect ( !stock::utf8_valid ( bad [ i ], stock::length ( bad [ i ] ) ), "bad bytes are not valid" );

	}

}

void tests::wide_text_round_trips ( check& report ) {

	const char* mixed = "path/\xC3\xA9t\xC3\xA9/\xE6\x97\xA5\xE6\x9C\xAC/\xF0\x9F\x98\x80.png";
	stock::list < wchar_t > wide;

	stock::widen ( mixed, stock::length ( mixed ), wide );
	report.same ( wide.count ( ), 18, "sixteen-bit units, two for the emoji" );
	report.same ( wide.data ( ) [ wide.count ( ) ], 0, "a zero follows the last unit" );
	report.same ( stock::wide_length ( wide.data ( ) ), 18, "wide length stops at the zero" );
	report.same ( stock::narrow ( wide.data ( ), wide.count ( ) ), mixed, "narrowing gives the same bytes back" );

	const wchar_t lone [ 3 ] = { L'a', static_cast < wchar_t > ( 0xD83D ), L'b' };

	report.same ( stock::narrow ( lone, 3 ), "a\xEF\xBF\xBD" "b", "a lone surrogate becomes the replacement" );

}

void tests::writer_formats_numbers ( check& report ) {

	stock::writer out;

	out.number ( 0 ).letter ( ' ' ).number ( -42 ).letter ( ' ' ).number ( LATHE_INT64_LEAST ).letter ( ' ' ).natural ( LATHE_UINT64_MOST );
	report.same ( out.take ( ), "0 -42 -9223372036854775808 18446744073709551615", "whole numbers" );
	out.clear ( );
	out.hex ( 255, 0 ).letter ( ' ' ).hex ( 255, 4 ).letter ( ' ' ).hex ( 0, 0 ).letter ( ' ' ).hex ( LATHE_UINT64_MOST, 0 );
	report.same ( out.take ( ), "ff 00ff 0 ffffffffffffffff", "hex with and without a width" );
	out.clear ( );
	out.padded ( 7, 3, '0' ).letter ( ' ' ).padded ( -7, 4, ' ' ).letter ( ' ' ).padded ( 12345, 2, '0' );
	report.same ( out.take ( ), "007   -7 12345", "padding" );
	out.clear ( );
	out.fixed ( 3.14159, 2 ).letter ( ' ' ).fixed ( -0.5, 0 ).letter ( ' ' ).fixed ( 2.5, 0 ).letter ( ' ' ).fixed ( 1.005, 3 ).letter ( ' ' ).fixed ( 0.999, 2 ).letter ( ' ' ).fixed ( 12.0, 3 );
	report.same ( out.take ( ), "3.14 -0 2 1.005 1.00 12.000", "fixed decimals round half to even" );
	out.clear ( );
	out.add ( "a" ).code ( 0xE9 ).code ( 0x1F600 ).repeat ( '.', 3 );
	report.same ( out.take ( ), "a\xC3\xA9\xF0\x9F\x98\x80...", "code points and repeats" );
	report.same ( out.size ( ), 10, "size counts bytes" );
	out.clear ( );
	out.bytes ( 512 ).letter ( ',' ).bytes ( 1536 ).letter ( ',' ).bytes ( 626688 ).letter ( ',' ).bytes ( 1468006 ).letter ( ',' ).bytes ( 5ll << 40 );
	report.same ( out.take ( ), "512 B,1.5 KB,612 KB,1.4 MB,5.0 TB", "sizes in bytes take the largest unit below them, one decimal under ten" );
	out.clear ( );
	out.duration ( 0.0404 ).letter ( ',' ).duration ( 0.9996 ).letter ( ',' ).duration ( 4.25 ).letter ( ',' ).duration ( 42.4 ).letter ( ',' ).duration ( 125.2 );
	report.same ( out.take ( ), "40 ms,1.0 s,4.2 s,42 s,2 min 5 s", "durations in milliseconds under a second, then seconds, then minutes" );
	report.expect ( stock::contains_folded ( "Wall bottom", "BOTT" ) && stock::contains_folded ( "Coin 5", "" ) && !stock::contains_folded ( "Coin 5", "coins" ) && !stock::contains_folded ( nullptr, "a" ), "a part is found in letters whatever its case" );
	report.expect ( stock::equal_folded ( "Shape 2D", "shape 2d" ) && stock::equal_folded ( "", "" ) && !stock::equal_folded ( "Shape", "Shape 2D" ) && !stock::equal_folded ( "Shape 2D", "Shape" ) && !stock::equal_folded ( nullptr, "a" ) && stock::equal_folded ( nullptr, nullptr ), "letters are equal whatever their case, and only when the lengths match" );
	out.clear ( );
	report.same ( out.take ( ), "", "clear empties the writer" );

}

void tests::arguments_split_like_windows ( check& report ) {

	stock::list < stock::text > parts;

	os::arguments_split ( L"\"C:\\Program Files\\lathe.exe\" --self-test --only  list", parts );
	report.same ( parts.count ( ), 4, "quoted program name and three arguments" );
	report.same ( parts.count ( ) == 4 ? parts [ 0 ] : stock::text ( ), "C:\\Program Files\\lathe.exe", "the program name keeps its spaces" );
	report.same ( parts.count ( ) == 4 ? parts [ 3 ] : stock::text ( ), "list", "runs of spaces separate once" );
	os::arguments_split ( L"lathe \"a b\" c\\\\d \"e\\\\\" \"f\\\"g\" h\"\"i \"j\"\"k\" \"\"", parts );
	report.same ( parts.count ( ), 8, "eight parts" );

	const char* wanted [ 8 ] = { "lathe", "a b", "c\\\\d", "e\\", "f\"g", "hi", "j\"k", "" };

	for ( int32_t i = 0; i < 8 && parts.count ( ) == 8; i++ )
		report.same ( parts [ i ], wanted [ i ], "quotes and backslashes follow the Windows rules" );

	os::arguments_split ( L"lathe \xE9\x65e5", parts );
	report.same ( parts.count ( ) == 2 ? parts [ 1 ] : stock::text ( ), "\xC3\xA9\xE6\x97\xA5", "arguments come out as UTF-8" );

}

void tests::dates_split_and_write ( check& report ) {

	stock::date_parts start = stock::dates_split ( 0 );

	report.expect ( start.year == 1970 && start.month == 1 && start.day == 1 && start.hour == 0 && start.weekday == 4, "time zero is Thursday, January 1, 1970" );

	stock::date_parts before = stock::dates_split ( -1 );

	report.expect ( before.year == 1969 && before.month == 12 && before.day == 31 && before.hour == 23 && before.minute == 59 && before.second == 59 && before.weekday == 3, "a nanosecond before it is the last second of 1969" );

	stock::date_parts leap = stock::dates_split ( stock::dates_days ( 2000, 2, 29 ) * DATES_DAY_SECONDS * DATES_SECOND );

	report.expect ( leap.year == 2000 && leap.month == 2 && leap.day == 29 && leap.weekday == 2, "February 29, 2000 was a Tuesday" );
	report.expect ( stock::dates_days ( 2001, 3, 1 ) - stock::dates_days ( 2001, 2, 28 ) == 1, "2001 has no February 29" );
	report.expect ( stock::dates_days ( 2100, 3, 1 ) - stock::dates_days ( 2100, 2, 28 ) == 1, "nor does 2100" );
	report.expect ( stock::dates_days ( 2400, 3, 1 ) - stock::dates_days ( 2400, 2, 28 ) == 2, "but 2400 does" );

	stock::date_parts made;

	made.year = 2026;
	made.month = 12;
	made.day = 18;
	made.hour = 15;
	made.minute = 41;
	made.second = 7;

	stock::date_parts back = stock::dates_split ( stock::dates_join ( made ) + 999999999ll );

	report.expect ( back.year == 2026 && back.month == 12 && back.day == 18 && back.hour == 15 && back.minute == 41 && back.second == 7 && back.weekday == 5, "a date comes back as it went in, on a Friday" );

	for ( int64_t day = -100000; day <= 100000; day += 97 ) {

		stock::date_parts some = stock::dates_split ( day * DATES_DAY_SECONDS * DATES_SECOND );

		if ( stock::dates_days ( some.year, some.month, some.day ) != day ) {

			report.expect ( false, "every day counts back to itself" );

			break;

		}

	}

	stock::writer day;
	stock::writer afternoon;
	stock::writer night;
	stock::writer noon;

	stock::dates_write_day ( back, day );
	stock::dates_write_time ( back, afternoon );
	made.hour = 0;
	made.minute = 5;
	stock::dates_write_time ( made, night );
	made.hour = 12;
	made.minute = 0;
	stock::dates_write_time ( made, noon );
	report.same ( stock::text ( day.get ( ) ), "Dec 18, 2026", "days are written the American way" );
	report.same ( stock::text ( afternoon.get ( ) ), "3:41 PM", "times on a twelve-hour clock" );
	report.same ( stock::text ( night.get ( ) ), "12:05 AM", "just after midnight is 12 AM" );
	report.same ( stock::text ( noon.get ( ) ), "12:00 PM", "and noon is 12 PM" );

}

void tests::reckoning_works_out_what_is_typed ( check& report ) {

	const char* typed [ 20 ] = { "2*3+1", "2+3*4", "(2+3)*4", "2^3^2", "-2^2", "2^-1", "10 % 4", " 7 ", "1e3", "1.5e-2*100", "sin(pi/2)", "deg(pi)", "clamp(5, 0, 3)", "lerp(0, 10, 0.25)", "min(3, max(1, 2))", "sqrt(16) + abs(-2)", "round(2.5) + floor(-1.5)", "--3", "tau / pi", "atan2(1, 1) * 4" };
	const double wanted [ 20 ] = { 7.0, 14.0, 20.0, 512.0, -4.0, 0.5, 2.0, 7.0, 1000.0, 1.5, 1.0, 180.0, 3.0, 2.5, 2.0, 6.0, 1.0, 3.0, 2.0, stock::pi };
	stock::text why;
	int32_t right = 0;

	for ( int32_t i = 0; i < 20; i++ ) {

		double out = 0.0;

		if ( stock::reckon ( typed [ i ], stock::length ( typed [ i ] ), 0.0, out, why ) && stock::abs ( out - wanted [ i ] ) < 1.0e-9 )
			right++;
		else
			report.expect ( false, typed [ i ] );

	}

	report.same ( right, 20, "sums, powers, brackets, constants and functions work out" );

	const char* changes [ 4 ] = { "+=5", "-= 3", "*=2", " /= 4" };
	const double after [ 4 ] = { 15.0, 7.0, 20.0, 2.5 };
	int32_t changed = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		double out = 0.0;

		changed += stock::reckon ( changes [ i ], stock::length ( changes [ i ] ), 10.0, out, why ) && out == after [ i ] ? 1 : 0;

	}

	report.same ( changed, 4, "+=, -=, *= and /= change the value the field holds" );

	const char* wrong [ 12 ] = { "", "  ", "2+", "(1+2", "foo", "foo(1)", "sin(1, 2)", "1/0", "1 2", "/=0", "sqrt(-1)", "3 % 0" };
	int32_t refused = 0;

	for ( int32_t i = 0; i < 12; i++ ) {

		double out = 42.0;
		bool fine = stock::reckon ( wrong [ i ], stock::length ( wrong [ i ] ), 1.0, out, why );

		refused += !fine && out == 42.0 && !why.empty ( ) ? 1 : 0;

	}

	report.same ( refused, 12, "mistakes are refused with a reason and leave the value alone" );

	stock::writer deep;
	double out = 0.0;

	for ( int32_t i = 0; i < 5000; i++ )
		deep.letter ( '(' );

	deep.letter ( '1' );

	for ( int32_t i = 0; i < 5000; i++ )
		deep.letter ( ')' );

	report.expect ( !stock::reckon ( deep.get ( ), deep.size ( ), 0.0, out, why ) && why.find ( "deeply" ) >= 0, "brackets nested past the limit are refused before they run out of stack" );

	stock::writer signs;

	for ( int32_t i = 0; i < 5000; i++ )
		signs.letter ( i % 2 == 0 ? '-' : '+' );

	signs.letter ( '1' );
	report.expect ( !stock::reckon ( signs.get ( ), signs.size ( ), 0.0, out, why ), "and so are thousands of signs" );

}

void tests::stock_tests ( suite& into ) {

	into.add ( "bytes_copy_fill_and_compare", bytes_copy_fill_and_compare );
	into.add ( "bytes_move_handles_overlap", bytes_move_handles_overlap );
	into.add ( "memory_slots_cover_every_size", memory_slots_cover_every_size );
	into.add ( "memory_blocks_keep_their_bytes", memory_blocks_keep_their_bytes );
	into.add ( "memory_counts_follow_use", memory_counts_follow_use );
	into.add ( "list_grows_and_keeps_order", list_grows_and_keeps_order );
	into.add ( "list_inserts_and_removes", list_inserts_and_removes );
	into.add ( "list_runs_constructors_and_destructors", list_runs_constructors_and_destructors );
	into.add ( "list_sorts_stably", list_sorts_stably );
	into.add ( "text_compares_and_searches", text_compares_and_searches );
	into.add ( "utf8_reads_and_writes_every_length", utf8_reads_and_writes_every_length );
	into.add ( "utf8_rejects_bad_bytes", utf8_rejects_bad_bytes );
	into.add ( "wide_text_round_trips", wide_text_round_trips );
	into.add ( "writer_formats_numbers", writer_formats_numbers );
	into.add ( "arguments_split_like_windows", arguments_split_like_windows );
	into.add ( "dates_split_and_write", dates_split_and_write );
	into.add ( "reckoning_works_out_what_is_typed", reckoning_works_out_what_is_typed );

}