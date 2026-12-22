#include "tests/grids_tests/grids_tests.h"
#include "stock/numbers/random/random.h"

bool tests::grids_open ( const char* path, const char* words, content::grid& out, stock::text& why ) {

	why = stock::text ( );

	return content::grids_read ( stock::text ( path ), reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ), out, why );

}

stock::text tests::grids_said ( const content::grid& of ) {

	stock::writer out;

	content::grids_write_lines ( of, ',', out );

	return out.take ( );

}

void tests::grids_read_four_formats ( check& report ) {

	const char* files [ 5 ] [ 2 ] = {
		{ "a.csv", "name,damage,offset.x\nsword,12.5,1\n\nlong bow,7,\n" },
		{ "a.tsv", "name\tdamage\toffset.x\nsword\t12.5\t1\nlong bow\t7\n" },
		{ "a.json", "[ { \"name\": \"sword\", \"damage\": 12.5, \"offset\": { \"x\": 1 } }, // later\n { \"name\": \"long bow\", \"damage\": 7 }, ]" },
		{ "a.xml", "<?xml version=\"1.0\"?><weapons><!-- two --><weapon name=\"sword\" damage=\"12.5\"><offset x=\"1\"/></weapon><weapon name=\"long bow\"><damage>7</damage></weapon></weapons>" },
		{ "a.json", "{ \"sword\": { \"damage\": 12.5, \"offset\": { \"x\": 1 } }, \"long bow\": { \"damage\": 7 } }" }
	};

	for ( int32_t i = 0; i < 5; i++ ) {

		content::grid read;
		stock::text why;
		bool fine = grids_open ( files [ i ] [ 0 ], files [ i ] [ 1 ], read, why );
		stock::text said = fine ? grids_said ( read ) : why;

		report.expect ( said == ( i == 4 ? "key,damage,offset.x\nsword,12.5,1\nlong bow,7,\n" : "name,damage,offset.x\nsword,12.5,1\nlong bow,7,\n" ), said.get ( ) );

	}

	content::grid quoted;
	stock::text why;
	bool fine = grids_open ( "a.csv", "\xEF\xBB\xBFname,text\r\na,\"one, \"\"two\"\"\nthree\"\r\nb,x\r\n", quoted, why );

	report.expect ( fine && quoted.rows.count ( ) == 2 && quoted.rows [ 0 ].cells [ 1 ].words == "one, \"two\"\nthree" && quoted.rows [ 1 ].line == 4 && quoted.columns [ 0 ] == "name", "quotes hold commas, quotes and lines, and a row knows its line" );

}

void tests::grids_write_what_they_read ( check& report ) {

	const char* files [ 5 ] [ 2 ] = {
		{ "a.csv", "\xEF\xBB\xBFname,text\r\na,\"one, \"\"two\"\"\nthree\"\r\nb,\r\n" },
		{ "a.tsv", "name\ttext\na\tone, two\n" },
		{ "a.json", "[{\"name\":\"a\",\"size\":3,\"on\":true,\"tags\":[\"x\",\"y\"],\"none\":[],\"at\":{\"x\":0.5,\"y\":\"1\"}}]" },
		{ "a.json", "{\"a\":{\"size\":-3},\"b\":{\"size\":2.25,\"on\":false}}" },
		{ "a.xml", "<items><item name=\"a &amp; b\" size=\"3\"><at x=\"1\" y=\"2\"/><note>hi</note></item><item name=\"c\"/></items>" }
	};

	for ( const auto& file : files ) {

		content::grid read;
		content::grid back;
		stock::writer once;
		stock::writer twice;
		stock::text why;
		bool fine = grids_open ( file [ 0 ], file [ 1 ], read, why );

		content::grids_write ( read, once );
		fine = fine && grids_open ( file [ 0 ], once.get ( ), back, why );
		content::grids_write ( back, twice );
		report.expect ( fine && grids_said ( read ) == grids_said ( back ) && stock::equal ( once.get ( ), twice.get ( ) ), once.get ( ) );

		if ( read.format == content::grid_format::COMMAS || read.format == content::grid_format::TABS )
			report.expect ( stock::equal ( once.get ( ), file [ 1 ] ), "a file with nothing changed is written as it was" );

	}

	stock::text why;
	const char* noted = "[ { \"a\": 1 } ] // mine";
	const char* marked = "<a><!-- mine --><b c=\"1\"/></a>";

	report.expect ( !content::grids_rewrites ( content::grid_format::JSON, noted, stock::length ( noted ), why ) && !content::grids_rewrites ( content::grid_format::XML, marked, stock::length ( marked ), why ) && content::grids_rewrites ( content::grid_format::JSON, noted, 14, why ), "a file with comments is not written over" );

}

void tests::grids_keep_lists_and_gaps ( check& report ) {

	content::grid read;
	content::grid back;
	stock::writer out;
	stock::text why;
	bool fine = grids_open ( "a.json", "[{\"n\":\"1\",\"a\":{\"x\":1},\"b\":2},{\"n\":\"2\",\"a\":{\"y\":3,\"x\":4},\"t\":[null,null,5]}]", read, why );

	report.expect ( fine, why.get ( ) );
	content::grids_write ( read, out );
	fine = grids_open ( "a.json", out.get ( ), back, why );

	int32_t y = content::grids_column ( back, stock::text ( "a.y" ) );
	int32_t place = content::grids_column ( back, stock::text ( "t.2" ) );

	report.expect ( fine && y > 0 && place > 0 && back.rows [ 1 ].cells [ y ].words == "3" && back.rows [ 1 ].cells [ place ].words == "5", fine ? out.get ( ) : why.get ( ) );

}

void tests::grids_say_what_is_wrong ( check& report ) {

	const char* files [ ] [ 3 ] = {
		{ "a.csv", "", "the file is empty; its first line names the columns" },
		{ "a.csv", "name,damage\na,1\na,2\n", "line 3 has the same name as line 2: a" },
		{ "a.csv", "name,damage\n,1\n", "line 2 has no name, the first column, which names the row" },
		{ "a.csv", "name,name\na,1\n", "two columns are named name" },
		{ "a.csv", "name\na,1\n", "line 2 has more values than the 1 columns the first line names" },
		{ "a.json", "3", "a table in JSON is a list of objects, or an object that holds one object for each key" },
		{ "a.json", "[{\"a\":1},2]", "row 2 is not an object" },
		{ "a.json", "[{\"a\":1,\"b.c\":2}]", "row 1 has a value named b.c; a dot in a name stands for a value inside another" },
		{ "a.json", "[{\"a\":1,\"b\":{\"7\":2}}]", "row 1 has an object with a value named 7; numbers stand for places in a list" },
		{ "a.xml", "<a><b c=\"1\"><d>1</d><d>2</d></b></a>", "line 1 gives d twice" },
		{ "a.txt", "a", "a table is a .csv, .tsv, .json or .xml file" }
	};

	for ( const auto& file : files ) {

		content::grid read;
		stock::text why;
		bool fine = grids_open ( file [ 0 ], file [ 1 ], read, why );

		report.expect ( !fine && why == file [ 2 ] && read.columns.empty ( ), why.get ( ) );

	}

	stock::writer deep;
	content::grid read;
	stock::text why;

	deep.add ( "[{\"a\":" );

	for ( int32_t i = 0; i < GRIDS_DEPTH_MOST + 1; i++ )
		deep.add ( "{\"b\":" );

	deep.letter ( '1' );

	for ( int32_t i = 0; i < GRIDS_DEPTH_MOST + 1; i++ )
		deep.letter ( '}' );

	deep.add ( "}]" );
	report.expect ( !grids_open ( "a.json", deep.get ( ), read, why ) && why.starts ( "row 1 holds objects more than " ), why.get ( ) );

}

void tests::grids_survive_damage ( check& report ) {

	const char* files [ 4 ] [ 2 ] = {
		{ "a.csv", "name,damage,\"off,set\"\nsword,12.5,1\nbow,\"7\n8\",\n" },
		{ "a.tsv", "name\tdamage\nsword\t12.5\n" },
		{ "a.json", "{\"sword\":{\"damage\":12.5,\"at\":{\"x\":1,\"tags\":[1,\"b\",null,true]}},\"bow\":{\"damage\":7}}" },
		{ "a.xml", "<a><b name=\"x\" y=\"2\"><at x=\"1\">t</at><c>&lt;d</c></b><b name=\"z\"/></a>" }
	};
	stock::random_state random = stock::random_seeded ( 41 );
	int32_t opened = 0;
	int32_t kept = 0;

	for ( int32_t i = 0; i < GRIDS_FUZZ; i++ ) {

		const auto& file = files [ i & 3 ];
		stock::list < uint8_t > bytes;
		content::grid read;
		content::grid back;
		stock::writer out;
		stock::text why;

		bytes.add ( reinterpret_cast < const uint8_t* > ( file [ 1 ] ), stock::length ( file [ 1 ] ) );

		for ( int64_t k = stock::random_range ( random, 0, 4 ); k > 0; k-- )
			bytes [ static_cast < int32_t > ( stock::random_range ( random, 0, bytes.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

		if ( stock::random_range ( random, 0, 3 ) == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_range ( random, 0, bytes.count ( ) ) ) );

		if ( !content::grids_read ( stock::text ( file [ 0 ] ), bytes.data ( ), bytes.count ( ), read, why ) ) {

			kept += read.rows.empty ( ) && read.columns.empty ( ) && !why.empty ( ) ? 1 : 0;

			continue;

		}

		opened++;
		content::grids_write ( read, out );
		kept += content::grids_read ( stock::text ( file [ 0 ] ), reinterpret_cast < const uint8_t* > ( out.get ( ) ), out.size ( ), back, why ) ? 1 : 0;

	}

	report.expect ( opened > GRIDS_FUZZ / 8, "some damaged tables still read" );
	report.same ( kept, GRIDS_FUZZ, "each is refused with a reason and nothing left behind, or is written and read back" );

}

void tests::grids_tests ( suite& into ) {

	into.add ( "grids_read_four_formats", grids_read_four_formats );
	into.add ( "grids_write_what_they_read", grids_write_what_they_read );
	into.add ( "grids_keep_lists_and_gaps", grids_keep_lists_and_gaps );
	into.add ( "grids_say_what_is_wrong", grids_say_what_is_wrong );
	into.add ( "grids_survive_damage", grids_survive_damage );

}