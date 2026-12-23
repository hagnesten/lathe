#include "tests/shade_spirv_tests/shade_spirv_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "tests/shade_parser_tests/shade_parser_tests.h"
#include "shade/spirv/words/words.h"
#include "stock/memory/bytes/bytes.h"

bool tests::spirv_result_first ( uint32_t code ) {

	return code == SPIRV_OP_EXT_INST_IMPORT || code == SPIRV_OP_LABEL || ( code >= SPIRV_OP_TYPE_VOID && code <= 39u );

}

bool tests::spirv_no_result ( uint32_t code ) {

	const uint32_t none [ ] = { 3u, 5u, 6u, 10u, 14u, 15u, 16u, 17u, 56u, 62u, 71u, 72u, 99u, 246u, 247u, 249u, 250u, 252u, 253u, 254u, 255u, SPIRV_OP_DEMOTE };

	for ( uint32_t each : none )
		if ( each == code )
			return true;

	return false;

}

tests::spirv_facts tests::spirv_read ( const stock::list < uint32_t >& words ) {

	spirv_facts facts;

	if ( words.count ( ) < SPIRV_HEADER_WORDS || words [ 0 ] != SPIRV_MAGIC || words [ 1 ] != SPIRV_VERSION_1_5 || words [ 4 ] != 0 )
		return facts;

	uint32_t bound = words [ 3 ];
	stock::list < uint8_t > defined;
	int32_t at = SPIRV_HEADER_WORDS;

	facts.header = true;
	facts.sizes = true;
	facts.unique = true;
	facts.bounded = true;
	defined.fill ( static_cast < int32_t > ( bound ), 0 );

	while ( at < words.count ( ) ) {

		uint32_t code = words [ at ] & 0xFFFFu;
		int32_t size = static_cast < int32_t > ( words [ at ] >> 16 );

		if ( size < 1 || at + size > words.count ( ) ) {

			facts.sizes = false;

			return facts;

		}

		int32_t place = spirv_no_result ( code ) ? 0 : spirv_result_first ( code ) ? 1 : 2;

		if ( place > 0 && place < size ) {

			uint32_t id = words [ at + place ];

			if ( id == 0 || id >= bound )
				facts.bounded = false;
			else if ( defined [ static_cast < int32_t > ( id ) ]++ != 0 )
				facts.unique = false;

		}

		if ( code == SPIRV_OP_ENTRY_POINT ) {

			facts.entries++;
			facts.model = words [ at + 1 ];

		}

		if ( code == SPIRV_OP_EXECUTION_MODE && words [ at + 2 ] == SPIRV_MODE_ORIGIN_UPPER_LEFT )
			facts.upper_left = true;

		if ( code == SPIRV_OP_EXECUTION_MODE && words [ at + 2 ] == SPIRV_MODE_LOCAL_SIZE && size == 6 )
			for ( int32_t i = 0; i < 3; i++ )
				facts.group [ i ] = words [ at + 3 + i ];

		facts.kills += code == SPIRV_OP_DEMOTE ? 1 : 0;
		facts.loops += code == 246u ? 1 : 0;
		facts.selections += code == 247u ? 1 : 0;
		facts.instructions++;
		at += size;

	}

	return facts;

}

void tests::shade_spirv_modules_are_well_formed ( check& report ) {

	shade::result vertex;
	shade::result pixel;
	shade::result compute;
	shade::option shift;

	shift.name = stock::text ( "SHIFT" );
	shift.value = 2;
	report.expect ( shade_gpu_compile ( shade_sprite_source, "sprite_vertex", nullptr, 0, vertex ), "the sprite vertex entry compiles" );
	report.expect ( shade_gpu_compile ( shade_sprite_source, "sprite_pixel", nullptr, 0, pixel ), "the sprite pixel entry compiles" );
	report.expect ( shade_gpu_compile ( shade_gpu_compute_source, "run", &shift, 1, compute ), "the compute test entry compiles" );

	spirv_facts seen [ 3 ] = { spirv_read ( vertex.words ), spirv_read ( pixel.words ), spirv_read ( compute.words ) };
	const uint32_t models [ 3 ] = { SPIRV_MODEL_VERTEX, SPIRV_MODEL_FRAGMENT, SPIRV_MODEL_COMPUTE };

	for ( int32_t i = 0; i < 3; i++ ) {

		report.expect ( seen [ i ].header, "the module starts with the SPIR-V 1.5 header" );
		report.expect ( seen [ i ].sizes, "every instruction's word count stays inside the module" );
		report.expect ( seen [ i ].unique && seen [ i ].bounded, "every result id is defined once and below the bound" );
		report.same ( seen [ i ].entries, 1, "one entry point" );
		report.same ( seen [ i ].model, models [ i ], "with the stage's execution model" );

	}

	report.expect ( seen [ 1 ].upper_left, "pixel shaders put the origin at the upper left" );
	report.expect ( seen [ 2 ].group [ 0 ] == 64 && seen [ 2 ].group [ 1 ] == 1 && seen [ 2 ].group [ 2 ] == 1, "the compute group size is 64 by 1 by 1" );
	report.same ( seen [ 1 ].kills, 0, "a branch on an option that is off leaves no discard behind" );
	report.expect ( seen [ 2 ].loops >= 5, "every loop gets a structured loop merge" );
	report.expect ( seen [ 2 ].selections >= 4, "ifs, short-circuits and choices get selection merges" );

}

int32_t tests::spirv_types_twice ( const stock::list < uint32_t >& words ) {

	stock::list < int32_t > types;
	int32_t twice = 0;

	for ( int32_t at = SPIRV_HEADER_WORDS; at < words.count ( ); at += static_cast < int32_t > ( words [ at ] >> 16 ) ) {

		uint32_t code = words [ at ] & 0xFFFFu;
		int32_t size = static_cast < int32_t > ( words [ at ] >> 16 );

		if ( code < SPIRV_OP_TYPE_VOID || code > SPIRV_OP_TYPE_FUNCTION || code == SPIRV_OP_TYPE_ARRAY || code == SPIRV_OP_TYPE_RUNTIME_ARRAY || code == SPIRV_OP_TYPE_STRUCT )
			continue;

		for ( int32_t before : types )
			twice += words [ before ] == words [ at ] && stock::bytes_equal ( words.data ( ) + before + 2, words.data ( ) + at + 2, ( size - 2 ) * 4 ) ? 1 : 0;

		types.push ( at );

	}

	return twice;

}

void tests::shade_spirv_writes_each_type_once ( check& report ) {

	const char* source = "float half ( float a ) {\n\treturn a * 0.5;\n}\nfloat twice ( float a ) {\n\treturn a * 2.0;\n}\nvoid none ( ) {\n}\ncompute ( 1, 1, 1 ) void run ( ) {\n\tnone ( );\n\tfloat a = half ( twice ( 3.0 ) );\n}";
	shade::result made;

	report.expect ( shade_gpu_compile ( source, "run", nullptr, 0, made ), "functions of the same shape compile" );
	report.same ( spirv_types_twice ( made.words ), 0, "and no type but arrays and structs is written twice, as Vulkan asks" );

}

void tests::shade_spirv_output_is_stable_and_follows_options ( check& report ) {

	shade::result first;
	shade::result again;
	shade::result outlined;
	shade::option on;

	on.name = stock::text ( "OUTLINED" );
	on.type = shade::scalar::BOOL;
	on.value = 1;
	shade_gpu_compile ( shade_sprite_source, "sprite_pixel", nullptr, 0, first );
	shade_gpu_compile ( shade_sprite_source, "sprite_pixel", nullptr, 0, again );
	shade_gpu_compile ( shade_sprite_source, "sprite_pixel", &on, 1, outlined );

	bool same = first.words.count ( ) == again.words.count ( ) && first.words.count ( ) > 0;

	for ( int32_t i = 0; same && i < first.words.count ( ); i++ )
		same = first.words [ i ] == again.words [ i ];

	report.expect ( same, "compiling the same source twice gives the same words" );
	report.same ( spirv_read ( outlined.words ).kills, 1, "turning the outline option on brings the discard back" );
	report.expect ( outlined.words.count ( ) > first.words.count ( ), "and makes the module larger" );

	shade::result mixed;
	const char* source = "compute ( 1, 1, 1 ) void run ( ) {\n\tint k = 3;\n\tfloat a = min ( k, 5.0 ) + mod ( k, 2 ) + clamp ( k, 0.5, 2 );\n}";

	report.expect ( shade_gpu_compile ( source, "run", nullptr, 0, mixed ), "built-ins whose first argument converts keep their later arguments" );
	report.expect ( spirv_read ( mixed.words ).unique, "and give a sound module" );

}

void tests::shade_spirv_tests ( suite& into ) {

	into.add ( "shade_spirv_modules_are_well_formed", shade_spirv_modules_are_well_formed );
	into.add ( "shade_spirv_writes_each_type_once", shade_spirv_writes_each_type_once );
	into.add ( "shade_spirv_output_is_stable_and_follows_options", shade_spirv_output_is_stable_and_follows_options );

}