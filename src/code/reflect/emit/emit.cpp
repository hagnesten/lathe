#include "code/reflect/emit/emit.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/formats/json/json.h"

void code::emit_module ( const model& of, stock::writer& out, bool guarded ) {

	stock::list < int32_t > order;

	emit_order ( of, order );
	out.add ( "#include \"lathe.h\"\n" );

	for ( const stock::text& header : of.headers )
		out.add ( "#include \"" ).add ( header ).add ( "\"\n" );

	out.letter ( '\n' );

	for ( int32_t i = 0; i < of.types.count ( ); i++ )
		out.add ( "int32_t lathe_type_" ).number ( i ).add ( " = -1;\n" );

	out.letter ( '\n' );

	for ( int32_t i = 0; i < of.types.count ( ); i++ )
		if ( of.types [ i ].told == model_told::NOTHING )
			out.add ( "template < >\nint32_t lathe::id_of < ::" ).add ( of.types [ i ].name ).add ( " > ( ) {\n\n\treturn lathe_type_" ).number ( i ).add ( ";\n\n}\n\n" );

	if ( guarded )
		emit_guard ( out );

	for ( int32_t s = 0; s < of.systems.count ( ); s++ ) {

		const model_system& one = of.systems [ s ];

		if ( !one.space.empty ( ) )
			out.add ( "namespace " ).add ( one.space ).add ( " {\n\n" );

		out.add ( "void " ).add ( one.name ).add ( " ( " );

		for ( int32_t p = 0; p < one.parameters.count ( ); p++ ) {

			if ( p > 0 )
				out.add ( ", " );

			out.add ( one.parameters [ p ].type_text ).letter ( ' ' ).add ( one.parameters [ p ].name.empty ( ) ? "unnamed" : one.parameters [ p ].name.get ( ) );

			if ( one.parameters [ p ].name.empty ( ) )
				out.number ( p );

		}

		out.add ( one.parameters.empty ( ) ? ");\n\n" : " );\n\n" );

		if ( !one.space.empty ( ) )
			out.add ( "}\n\n" );

		emit_glue ( of, s, out, guarded );

	}

	for ( const model_importer& one : of.importers ) {

		if ( !one.space.empty ( ) )
			out.add ( "namespace " ).add ( one.space ).add ( " {\n\n" );

		out.add ( "void " ).add ( one.name ).add ( " ( const lathe::import_source& from, lathe::import_result& into );\n\n" );

		if ( !one.space.empty ( ) )
			out.add ( "}\n\n" );

	}

	for ( const model_check& one : of.checks ) {

		if ( !one.space.empty ( ) )
			out.add ( "namespace " ).add ( one.space ).add ( " {\n\n" );

		out.add ( "void " ).add ( one.name ).add ( " ( const lathe::import_source& from, lathe::check_notes& notes );\n\n" );

		if ( !one.space.empty ( ) )
			out.add ( "}\n\n" );

	}

	for ( int32_t i = 0; i < of.errands.count ( ); i++ )
		emit_errand_call ( of, i, out );

	for ( const model_trial& one : of.trials ) {

		if ( !one.space.empty ( ) )
			out.add ( "namespace " ).add ( one.space ).add ( " {\n\n" );

		out.add ( "void " ).add ( one.name ).add ( " ( lathe::trial& at );\n\n" );

		if ( !one.space.empty ( ) )
			out.add ( "}\n\n" );

	}

	for ( int32_t i = 0; i < of.types.count ( ); i++ ) {

		const model_type& one = of.types [ i ];

		if ( one.upgrade.empty ( ) )
			continue;

		if ( !one.upgrade_space.empty ( ) )
			out.add ( "namespace " ).add ( one.upgrade_space ).add ( " {\n\n" );

		out.add ( "void " ).add ( one.upgrade_name ).add ( " ( const lathe::older& from, ::" ).add ( one.name ).add ( "& now );\n\n" );

		if ( !one.upgrade_space.empty ( ) )
			out.add ( "}\n\n" );

		out.add ( "void lathe_upgrade_" ).number ( i ).add ( " ( const lathe::older& from, void* now ) {\n\n\t" ).add ( one.upgrade ).add ( " ( from, *static_cast < ::" ).add ( one.name ).add ( "* > ( now ) );\n\n}\n\n" );

	}

	for ( int32_t b = 0; b < of.blocks.count ( ); b++ ) {

		const stock::text& name = of.blocks [ b ].name;

		out.add ( "constinit const ::" ).add ( name ).add ( " lathe_block_defaults_" ).number ( b ).add ( " { };\n\n" );
		out.add ( "void lathe_block_" ).number ( b ).add ( " ( void* self, lathe::sound_span& span ) {\n\n\tstatic_cast < ::" ).add ( name ).add ( "* > ( self )->run ( span );\n\n}\n\n" );

	}

	out.add ( "const lathe::engine* lathe::engine_calls = nullptr;\n\n" );
	out.add ( "#if defined ( __ELF__ )\nextern \"C\" __attribute__ ( ( visibility ( \"default\" ) ) ) int32_t lathe_module ( lathe::registry* into );\n#endif\n\n" );
	out.add ( "extern \"C\" __declspec ( dllexport ) int32_t lathe_module ( lathe::registry* into ) {\n\n\tconst lathe::engine* calls = into->calls;\n\tbool fine = true;\n\n\tlathe::engine_calls = calls;\n\n" );

	for ( int32_t i = 0; i < of.types.count ( ); i++ ) {

		if ( !of.types [ i ].builtin )
			continue;

		out.add ( "\tlathe_type_" ).number ( i ).add ( " = calls->type_find ( into, \"" ).add ( of.types [ i ].register_name ).add ( "\" );\n" );

	}

	out.letter ( '\n' );

	for ( int32_t index : order )
		emit_type ( of, index, out );

	for ( int32_t s = 0; s < of.systems.count ( ); s++ )
		emit_system ( of, s, out );

	for ( int32_t b = 0; b < of.blocks.count ( ); b++ )
		emit_block ( of, b, out );

	for ( int32_t i = 0; i < of.importers.count ( ); i++ )
		emit_importer ( of, i, out );

	for ( int32_t i = 0; i < of.checks.count ( ); i++ )
		emit_check ( of, i, out );

	for ( int32_t i = 0; i < of.errands.count ( ); i++ )
		emit_errand ( of, i, out );

	for ( const model_trial& one : of.trials )
		emit_trial ( one, out );

	out.add ( "\treturn fine ? 0 : 1;\n\n}\n" );
	emit_runtime ( out );

}

void code::emit_guard ( stock::writer& out ) {

	const char* kinds [ 8 ] [ 2 ] = {
		{ "add_overflow", "a sum does not fit its type" },
		{ "sub_overflow", "a difference does not fit its type" },
		{ "mul_overflow", "a product does not fit its type" },
		{ "negate_overflow", "a negated number does not fit its type" },
		{ "divrem_overflow", "division by zero, or a quotient that does not fit its type" },
		{ "shift_out_of_bounds", "a shift by less than nothing or by more bits than there are" },
		{ "out_of_bounds", "an index outside its array" },
		{ "type_mismatch_v1", "an empty pointer is used" }
	};

	out.add ( "#define LATHE_GUARD_NOTES 64\n#define LATHE_GUARD_TOLD 0xFFFFFFFFu\n\n" );
	out.add ( "struct lathe_guard_place {\n\n\tconst char* file;\n\tuint32_t line;\n\tuint32_t column;\n\n};\n\n" );
	out.add ( "struct lathe_guard_note {\n\n\tconst char* file;\n\tuint32_t line;\n\tuint32_t column;\n\tconst char* words;\n\n};\n\n" );
	out.add ( "lathe_guard_note lathe_guard_notes [ LATHE_GUARD_NOTES ];\nint32_t lathe_guard_count = 0;\n\n" );
	out.add ( "__attribute__ ( ( no_sanitize ( \"undefined\" ) ) ) void lathe_guard_keep ( void* given, const char* words ) {\n\n\tlathe_guard_place& place = *static_cast < lathe_guard_place* > ( given );\n\tuint32_t column = __atomic_exchange_n ( &place.column, LATHE_GUARD_TOLD, __ATOMIC_RELAXED );\n\n\tif ( column == LATHE_GUARD_TOLD )\n\t\treturn;\n\n\tint32_t at = __atomic_fetch_add ( &lathe_guard_count, 1, __ATOMIC_RELAXED );\n\n\tif ( at >= LATHE_GUARD_NOTES )\n\t\treturn;\n\n\tlathe_guard_notes [ at ].file = place.file;\n\tlathe_guard_notes [ at ].line = place.line;\n\tlathe_guard_notes [ at ].column = column;\n\t__atomic_store_n ( &lathe_guard_notes [ at ].words, words, __ATOMIC_RELEASE );\n\n}\n\n" );
	out.add ( "__attribute__ ( ( no_sanitize ( \"undefined\" ) ) ) void lathe_guard_tell ( lathe::context& at ) {\n\n\tint32_t count = __atomic_load_n ( &lathe_guard_count, __ATOMIC_RELAXED );\n\n\tfor ( int32_t i = 0; i < count && i < LATHE_GUARD_NOTES; i++ ) {\n\n\t\tlathe_guard_note& one = lathe_guard_notes [ i ];\n\t\tconst char* words = __atomic_exchange_n ( &one.words, nullptr, __ATOMIC_ACQUIRE );\n\n\t\tif ( words )\n\t\t\tlathe::report { &at }.fault ( \"{}({},{}): {}\", one.file, one.line, one.column, words );\n\n\t}\n\n}\n\n" );
	out.add ( "extern \"C\" {\n\n" );

	for ( int32_t i = 0; i < 8; i++ )
		out.add ( "\tvoid __ubsan_handle_" ).add ( kinds [ i ] [ 0 ] ).add ( " ( void* given, ... ) {\n\n\t\tlathe_guard_keep ( given, \"" ).add ( kinds [ i ] [ 1 ] ).add ( "\" );\n\n\t}\n\n" );

	out.add ( "}\n\n" );

}

void code::emit_runtime ( stock::writer& out ) {

	out.add ( "\nextern \"C\" {\n\n\t__attribute__ ( ( used ) ) int _fltused = 0;\n\n" );
	out.add ( "\t__attribute__ ( ( no_builtin ) ) void* memset ( void* to, int value, size_t size ) {\n\n\t\tunsigned char* out = static_cast < unsigned char* > ( to );\n\n\t\twhile ( size-- > 0 )\n\t\t\t*out++ = static_cast < unsigned char > ( value );\n\n\t\treturn to;\n\n\t}\n\n" );
	out.add ( "\t__attribute__ ( ( no_builtin ) ) void* memcpy ( void* to, const void* from, size_t size ) {\n\n\t\tunsigned char* out = static_cast < unsigned char* > ( to );\n\t\tconst unsigned char* in = static_cast < const unsigned char* > ( from );\n\n\t\twhile ( size-- > 0 )\n\t\t\t*out++ = *in++;\n\n\t\treturn to;\n\n\t}\n\n" );
	out.add ( "\t__attribute__ ( ( no_builtin ) ) void* memmove ( void* to, const void* from, size_t size ) {\n\n\t\tunsigned char* out = static_cast < unsigned char* > ( to );\n\t\tconst unsigned char* in = static_cast < const unsigned char* > ( from );\n\n\t\tif ( out <= in || out >= in + size ) {\n\n\t\t\twhile ( size-- > 0 )\n\t\t\t\t*out++ = *in++;\n\n\t\t\treturn to;\n\n\t\t}\n\n\t\tout += size;\n\t\tin += size;\n\n\t\twhile ( size-- > 0 )\n\t\t\t*--out = *--in;\n\n\t\treturn to;\n\n\t}\n\n" );
	out.add ( "\t__attribute__ ( ( no_builtin ) ) int memcmp ( const void* a, const void* b, size_t size ) {\n\n\t\tconst unsigned char* one = static_cast < const unsigned char* > ( a );\n\t\tconst unsigned char* two = static_cast < const unsigned char* > ( b );\n\n\t\tfor ( size_t i = 0; i < size; i++ )\n\t\t\tif ( one [ i ] != two [ i ] )\n\t\t\t\treturn one [ i ] < two [ i ] ? -1 : 1;\n\n\t\treturn 0;\n\n\t}\n\n}\n" );

}

bool code::emit_waits ( const model& of, int32_t record, const stock::list < uint8_t >& placed ) {

	return record >= 0 && !of.types [ record ].builtin && !placed [ record ];

}

void code::emit_order ( const model& of, stock::list < int32_t >& out ) {

	stock::list < uint8_t > placed;

	out.clear ( );
	placed.fill ( of.types.count ( ), 0 );

	for ( int32_t round = 0; round < of.types.count ( ); round++ ) {

		for ( int32_t i = 0; i < of.types.count ( ); i++ ) {

			if ( placed [ i ] || of.types [ i ].builtin )
				continue;

			bool ready = of.types [ i ].of == MODEL_NONE || of.types [ of.types [ i ].of ].builtin || placed [ of.types [ i ].of ];

			for ( const model_field& field : of.types [ i ].fields )
				if ( emit_waits ( of, field.record, placed ) || emit_waits ( of, field.item_record, placed ) )
					ready = false;

			if ( !ready )
				continue;

			placed [ i ] = 1;
			out.push ( i );

		}

	}

}

void code::emit_type ( const model& of, int32_t index, stock::writer& out ) {

	const model_type& one = of.types [ index ];

	out.add ( "\t{\n\n" );

	if ( !one.fields.empty ( ) )
		out.add ( "\t\tlathe::field_info fields [ " ).number ( one.fields.count ( ) ).add ( " ];\n" );

	if ( one.role != model_role::TAG )
		out.add ( "\t\t::" ).add ( one.name ).add ( " defaults { };\n" );

	out.add ( "\t\tlathe::type_info info;\n\n" );

	for ( int32_t f = 0; f < one.fields.count ( ); f++ ) {

		const model_field& field = one.fields [ f ];

		out.add ( "\t\tfields [ " ).number ( f ).add ( " ].name = \"" ).add ( field.name ).add ( "\";\n" );
		out.add ( "\t\tfields [ " ).number ( f ).add ( " ].kind = " ).add ( emit_kind_name ( field.kind ) ).add ( ";\n" );
		out.add ( "\t\tfields [ " ).number ( f ).add ( " ].offset = static_cast < int32_t > ( __builtin_offsetof ( ::" ).add ( one.name ).add ( ", " ).add ( field.name ).add ( " ) );\n" );
		out.add ( "\t\tfields [ " ).number ( f ).add ( " ].count = " ).number ( field.count ).add ( ";\n" );

		if ( field.record >= 0 )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].record = lathe_type_" ).number ( field.record ).add ( ";\n" );

		if ( field.item != model_kind::BUFFER )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].item = " ).add ( emit_kind_name ( field.item ) ).add ( ";\n" );

		if ( field.item_record >= 0 )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].item_record = lathe_type_" ).number ( field.item_record ).add ( ";\n" );

		if ( field.keyed )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].keyed = true;\n" );

		if ( !field.was.empty ( ) )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].was = \"" ).add ( field.was ).add ( "\";\n" );

		if ( !field.choices.empty ( ) )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].choices = \"" ).add ( field.choices ).add ( "\";\n" );

		if ( field.replicate != 0 )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].replicate = " ).number ( field.replicate ).add ( ";\n" );

		if ( !field.step.empty ( ) )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].step = static_cast < float > ( " ).add ( field.step ).add ( " );\n" );

		if ( !field.least.empty ( ) ) {

			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].least = static_cast < double > ( " ).add ( field.least ).add ( " );\n" );
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].most = static_cast < double > ( " ).add ( field.most ).add ( " );\n" );

		}

		if ( !field.unit.empty ( ) ) {

			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].unit = " );
			stock::json_escape ( out, field.unit.get ( ), field.unit.size ( ) );
			out.add ( ";\n" );

		}

		if ( !field.object.empty ( ) )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].object = \"" ).add ( field.object ).add ( "\";\n" );

		if ( !field.tip.empty ( ) ) {

			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].tip = " );
			stock::json_escape ( out, field.tip.get ( ), field.tip.size ( ) );
			out.add ( ";\n" );

		}

		if ( field.hidden )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].hidden = true;\n" );

		if ( field.unsaved )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].unsaved = true;\n" );

		if ( field.translated )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].translated = true;\n" );

		if ( field.typed )
			out.add ( "\t\tfields [ " ).number ( f ).add ( " ].typed = true;\n" );

	}

	out.add ( "\t\tinfo.name = \"" ).add ( one.register_name ).add ( "\";\n" );
	out.add ( "\t\tinfo.size = static_cast < int32_t > ( sizeof ( ::" ).add ( one.name ).add ( " ) );\n" );
	out.add ( "\t\tinfo.align = static_cast < int32_t > ( alignof ( ::" ).add ( one.name ).add ( " ) );\n" );
	out.add ( "\t\tinfo.role = " ).add ( emit_role_name ( one.role ) ).add ( ";\n" );
	out.add ( "\t\tinfo.clock = " ).add ( one.frame ? "lathe::type_clock::FRAME" : "lathe::type_clock::TICK" ).add ( ";\n" );
	out.add ( "\t\tinfo.interpolated = " ).add ( one.interpolated ? "true" : "false" ).add ( ";\n" );

	if ( one.replicated )
		out.add ( "\t\tinfo.replicated = true;\n" );

	if ( one.flow != 0 )
		out.add ( "\t\tinfo.flow = " ).add ( one.flow == 1 ? "lathe::net_flow::TO_SERVER" : "lathe::net_flow::TO_CLIENTS" ).add ( ";\n" );

	if ( one.unreliable )
		out.add ( "\t\tinfo.unreliable = true;\n" );

	if ( one.guessed )
		out.add ( "\t\tinfo.guessed = true;\n" );

	if ( !one.needs.empty ( ) )
		out.add ( "\t\tinfo.needs = \"" ).add ( one.needs ).add ( "\";\n" );

	if ( one.typed ) {

		out.add ( "\t\tinfo.typed = " );
		stock::json_escape ( out, one.typed_tip.get ( ), one.typed_tip.size ( ) );
		out.add ( ";\n" );

	}

	if ( !one.rows.empty ( ) )
		out.add ( "\t\tinfo.rows = \"" ).add ( one.rows ).add ( "\";\n" );

	if ( !one.was.empty ( ) )
		out.add ( "\t\tinfo.was = \"" ).add ( one.was ).add ( "\";\n" );

	if ( one.version != 1 )
		out.add ( "\t\tinfo.version = " ).number ( one.version ).add ( ";\n" );

	if ( !one.upgrade.empty ( ) )
		out.add ( "\t\tinfo.upgrade = lathe_upgrade_" ).number ( index ).add ( ";\n" );

	if ( one.told != model_told::NOTHING )
		out.add ( "\t\tinfo.told = lathe::type_told::" ).add ( one.told == model_told::LOST ? "LOST" : "GAINED" ).add ( ";\n\t\tinfo.of = lathe_type_" ).number ( one.of ).add ( ";\n" );

	if ( !one.fields.empty ( ) )
		out.add ( "\t\tinfo.fields = fields;\n\t\tinfo.field_count = " ).number ( one.fields.count ( ) ).add ( ";\n" );

	if ( one.role != model_role::TAG )
		out.add ( "\t\tinfo.defaults = &defaults;\n" );

	out.add ( "\t\tlathe_type_" ).number ( index ).add ( " = calls->type_add ( into, &info );\n\t\tfine = fine && lathe_type_" ).number ( index ).add ( " >= 0;\n\n\t}\n\n" );

}

void code::emit_system ( const model& of, int32_t index, stock::writer& out ) {

	const model_system& one = of.systems [ index ];
	stock::list < int32_t > reads;
	stock::list < int32_t > writes;
	int32_t query = 0;

	for ( const model_parameter& given : one.parameters ) {

		if ( given.kind == parameter_kind::QUERY || given.kind == parameter_kind::RAYS || given.kind == parameter_kind::TILES || given.kind == parameter_kind::WAYS || given.kind == parameter_kind::FAMILY || given.kind == parameter_kind::RANDOM || given.kind == parameter_kind::SEATS )
			for ( const model_term& term : given.terms )
				( term.write ? writes : reads ).push ( term.type );
		else if ( given.kind == parameter_kind::RESOURCE_READ || given.kind == parameter_kind::EVENTS )
			reads.push ( given.type );
		else if ( given.kind == parameter_kind::RESOURCE_WRITE || given.kind == parameter_kind::EMIT )
			writes.push ( given.type );

	}

	out.add ( "\t{\n\n\t\tlathe::system_info info;\n" );

	for ( const model_parameter& given : one.parameters ) {

		if ( given.kind != parameter_kind::QUERY || given.terms.empty ( ) )
			continue;

		out.add ( "\t\tconst int32_t query_types_" ).number ( query ).add ( " [ " ).number ( given.terms.count ( ) ).add ( " ] = { " );

		for ( int32_t t = 0; t < given.terms.count ( ); t++ )
			out.add ( t > 0 ? ", " : "" ).add ( "lathe_type_" ).number ( given.terms [ t ].type );

		out.add ( " };\n\t\tconst lathe::access query_accesses_" ).number ( query ).add ( " [ " ).number ( given.terms.count ( ) ).add ( " ] = { " );

		for ( int32_t t = 0; t < given.terms.count ( ); t++ )
			out.add ( t > 0 ? ", " : "" ).add ( given.terms [ t ].write ? "lathe::access::WRITE" : "lathe::access::READ" );

		out.add ( " };\n" );
		query++;

	}

	if ( query > 0 )
		out.add ( "\t\tlathe::query_info queries [ " ).number ( query ).add ( " ];\n" );

	if ( !reads.empty ( ) ) {

		out.add ( "\t\tconst int32_t reads [ " ).number ( reads.count ( ) ).add ( " ] = { " );

		for ( int32_t i = 0; i < reads.count ( ); i++ )
			out.add ( i > 0 ? ", " : "" ).add ( "lathe_type_" ).number ( reads [ i ] );

		out.add ( " };\n" );

	}

	if ( !writes.empty ( ) ) {

		out.add ( "\t\tconst int32_t writes [ " ).number ( writes.count ( ) ).add ( " ] = { " );

		for ( int32_t i = 0; i < writes.count ( ); i++ )
			out.add ( i > 0 ? ", " : "" ).add ( "lathe_type_" ).number ( writes [ i ] );

		out.add ( " };\n" );

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		const stock::list < stock::text >& names = side == 0 ? one.before : one.after;

		if ( names.empty ( ) )
			continue;

		out.add ( "\t\tconst char* const " ).add ( side == 0 ? "before" : "after" ).add ( " [ " ).number ( names.count ( ) ).add ( " ] = { " );

		for ( int32_t i = 0; i < names.count ( ); i++ )
			out.add ( i > 0 ? ", " : "" ).letter ( '"' ).add ( names [ i ] ).letter ( '"' );

		out.add ( " };\n" );

	}

	out.letter ( '\n' );

	for ( int32_t q = 0; q < query; q++ ) {

		int32_t count = 0;
		int32_t seen = 0;

		for ( const model_parameter& given : one.parameters ) {

			if ( given.kind != parameter_kind::QUERY || given.terms.empty ( ) )
				continue;

			if ( seen++ == q )
				count = given.terms.count ( );

		}

		out.add ( "\t\tqueries [ " ).number ( q ).add ( " ].types = query_types_" ).number ( q ).add ( ";\n" );
		out.add ( "\t\tqueries [ " ).number ( q ).add ( " ].accesses = query_accesses_" ).number ( q ).add ( ";\n" );
		out.add ( "\t\tqueries [ " ).number ( q ).add ( " ].count = " ).number ( count ).add ( ";\n" );

	}

	out.add ( "\t\tinfo.name = \"" ).add ( one.name ).add ( "\";\n" );
	out.add ( "\t\tinfo.when = " ).add ( emit_phase_name ( one.when ) ).add ( ";\n" );
	out.add ( "\t\tinfo.run = lathe_glue_" ).number ( index ).add ( ";\n" );

	if ( !reads.empty ( ) )
		out.add ( "\t\tinfo.reads = reads;\n\t\tinfo.read_count = " ).number ( reads.count ( ) ).add ( ";\n" );

	if ( !writes.empty ( ) )
		out.add ( "\t\tinfo.writes = writes;\n\t\tinfo.write_count = " ).number ( writes.count ( ) ).add ( ";\n" );

	if ( !one.before.empty ( ) )
		out.add ( "\t\tinfo.before = before;\n\t\tinfo.before_count = " ).number ( one.before.count ( ) ).add ( ";\n" );

	if ( !one.after.empty ( ) )
		out.add ( "\t\tinfo.after = after;\n\t\tinfo.after_count = " ).number ( one.after.count ( ) ).add ( ";\n" );

	if ( query > 0 )
		out.add ( "\t\tinfo.queries = queries;\n\t\tinfo.query_count = " ).number ( query ).add ( ";\n" );

	if ( one.ahead )
		out.add ( "\t\tinfo.ahead = true;\n" );

	if ( one.always )
		out.add ( "\t\tinfo.always = true;\n" );

	if ( !one.scene.empty ( ) ) {

		out.add ( "\t\tinfo.scene = " );
		stock::json_escape ( out, one.scene.get ( ), one.scene.size ( ) );
		out.add ( ";\n" );

	}

	if ( one.parallel )
		out.add ( "\t\tinfo.parallel = true;\n" );

	if ( model_takes ( one, model_outside ) )
		out.add ( "\t\tinfo.ordered = true;\n" );

	if ( model_keeps ( one ) )
		out.add ( "\t\tinfo.keeps = true;\n" );

	out.add ( "\t\tfine = fine && calls->system_add ( into, &info ) >= 0;\n\n\t}\n\n" );

}

void code::emit_block ( const model& of, int32_t index, stock::writer& out ) {

	const model_block& one = of.blocks [ index ];
	int32_t knobs = one.knobs.count ( );

	out.add ( "\t{\n\n\t\tlathe::block_info info;\n" );

	if ( knobs > 0 )
		out.add ( "\t\tlathe::block_setting settings [ " ).number ( knobs ).add ( " ];\n" );

	out.letter ( '\n' );

	for ( int32_t k = 0; k < knobs; k++ ) {

		const model_knob& knob = one.knobs [ k ];

		out.add ( "\t\tsettings [ " ).number ( k ).add ( " ].name = \"" ).add ( knob.name ).add ( "\";\n" );
		out.add ( "\t\tsettings [ " ).number ( k ).add ( " ].offset = static_cast < int32_t > ( __builtin_offsetof ( ::" ).add ( one.name ).add ( ", " ).add ( knob.name ).add ( " ) );\n" );
		out.add ( "\t\tsettings [ " ).number ( k ).add ( " ].least = static_cast < float > ( " ).add ( knob.least ).add ( " );\n" );
		out.add ( "\t\tsettings [ " ).number ( k ).add ( " ].most = static_cast < float > ( " ).add ( knob.most ).add ( " );\n" );

	}

	out.add ( "\t\tinfo.name = \"" ).add ( one.register_name ).add ( "\";\n" );
	out.add ( "\t\tinfo.size = static_cast < int32_t > ( sizeof ( ::" ).add ( one.name ).add ( " ) );\n" );
	out.add ( "\t\tinfo.align = static_cast < int32_t > ( alignof ( ::" ).add ( one.name ).add ( " ) );\n" );
	out.add ( "\t\tinfo.channels = " ).number ( one.stereo ? 2 : 1 ).add ( ";\n" );
	out.add ( "\t\tinfo.defaults = &lathe_block_defaults_" ).number ( index ).add ( ";\n" );
	out.add ( "\t\tinfo.run = lathe_block_" ).number ( index ).add ( ";\n" );

	if ( knobs > 0 )
		out.add ( "\t\tinfo.settings = settings;\n\t\tinfo.setting_count = " ).number ( knobs ).add ( ";\n" );

	out.add ( "\t\tfine = fine && calls->block_add ( into, &info ) >= 0;\n\n\t}\n\n" );

}

void code::emit_check ( const model& of, int32_t index, stock::writer& out ) {

	const model_check& one = of.checks [ index ];
	uint64_t stamp = of.stamp;

	if ( !one.version.empty ( ) )
		stamp = stock::hash_bytes ( one.version.get ( ), one.version.size ( ) );

	for ( const stock::text& ending : one.endings ) {

		out.add ( "\t{\n\n\t\tlathe::check_info info;\n\n" );
		out.add ( "\t\tinfo.ending = \"" ).add ( ending ).add ( "\";\n" );
		out.add ( "\t\tinfo.stamp = 0x" ).hex ( stamp, 16 ).add ( "ull;\n" );
		out.add ( "\t\tinfo.run = " ).add ( one.function ).add ( ";\n" );
		out.add ( "\t\tfine = fine && calls->check_add ( into, &info ) >= 0;\n\n\t}\n\n" );

	}

}

void code::emit_trial ( const model_trial& one, stock::writer& out ) {

	stock::writer name;

	if ( !one.space.empty ( ) )
		name.add ( one.space ).add ( "::" );

	out.add ( "\t{\n\n\t\tlathe::trial_info info;\n\n" );
	emit_words ( "\t\tinfo.name = ", emit_called ( name.add ( one.name ).take ( ) ), out );
	emit_words ( "\t\tinfo.title = ", one.title, out );
	emit_words ( "\t\tinfo.scene = ", one.scene, out );
	emit_words ( "\t\tinfo.file = ", one.file, out );
	out.add ( "\t\tinfo.line = " ).number ( one.line ).add ( ";\n" );

	if ( one.most > 0.0 )
		out.add ( "\t\tinfo.most = " ).real ( one.most ).add ( ";\n" );

	out.add ( "\t\tinfo.run = " ).add ( one.function ).add ( ";\n" );
	out.add ( "\t\tfine = fine && calls->trial_add ( into, &info ) >= 0;\n\n\t}\n\n" );

}

void code::emit_words ( const char* before, const stock::text& words, stock::writer& out ) {

	out.add ( before );
	stock::json_escape ( out, words.get ( ), words.size ( ) );
	out.add ( ";\n" );

}

stock::text code::emit_called ( const stock::text& name ) {

	stock::writer out;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char letter = name [ i ];
		char before = i > 0 ? name [ i - 1 ] : '_';
		bool raised = letter >= 'A' && letter <= 'Z';

		if ( letter == ':' && before == ':' )
			continue;

		if ( raised && ( ( before >= 'a' && before <= 'z' ) || ( before >= '0' && before <= '9' ) ) )
			out.letter ( '_' );

		if ( letter == ':' )
			out.letter ( '_' );
		else
			out.letter ( raised ? static_cast < char > ( letter + 32 ) : letter );

	}

	return out.take ( );

}

void code::emit_errand_call ( const model& of, int32_t index, stock::writer& out ) {

	const model_errand& one = of.errands [ index ];

	if ( !one.space.empty ( ) )
		out.add ( "namespace " ).add ( one.space ).add ( " {\n\n" );

	out.add ( "void " ).add ( one.name ).add ( one.aims ? " ( lathe::aim&" : one.shows ? " ( lathe::pane&" : " ( lathe::desk&" );

	for ( const model_input& input : one.inputs )
		out.add ( ", " ).add ( input.written );

	for ( int32_t part : one.parts )
		out.add ( ", const ::" ).add ( of.types [ part ].name ).letter ( '&' );

	out.add ( " );\n\n" );

	if ( !one.space.empty ( ) )
		out.add ( "}\n\n" );

	if ( one.aims ) {

		out.add ( "void lathe_errand_" ).number ( index ).add ( " ( lathe::aim& at ) {\n\n\t" ).add ( one.function ).add ( " ( at );\n\n}\n\n" );

		return;

	}

	if ( one.shows || !one.parts.empty ( ) ) {

		out.add ( "void lathe_errand_" ).number ( index ).add ( one.shows ? " ( lathe::pane& at, const void* const*" : " ( lathe::desk& at, const void* const*" ).add ( one.parts.empty ( ) ? "" : " parts" ).add ( " ) {\n\n\t" ).add ( one.function ).add ( " ( at" );

		for ( int32_t i = 0; i < one.parts.count ( ); i++ )
			out.add ( ", *static_cast < const ::" ).add ( of.types [ one.parts [ i ] ].name ).add ( "* > ( parts [ " ).number ( i ).add ( " ] )" );

		out.add ( " );\n\n}\n\n" );

		return;

	}

	out.add ( "void lathe_errand_" ).number ( index ).add ( " ( lathe::desk& at, const lathe::errand_value* given ) {\n\n\t" ).add ( one.function ).add ( " ( at" );

	for ( int32_t i = 0; i < one.inputs.count ( ); i++ ) {

		const stock::text& kind = one.inputs [ i ].kind;

		out.add ( ", " );

		if ( kind == "WHOLE" || kind == "NUMBER" )
			out.add ( "static_cast < " ).add ( one.inputs [ i ].written ).add ( " > ( " );

		out.add ( "given [ " ).number ( i ).add ( kind == "TEXT" ? " ].text" : " ].number" );

		if ( kind == "WHOLE" || kind == "NUMBER" )
			out.add ( " )" );
		else if ( kind == "TRUTH" )
			out.add ( " != 0.0" );

	}

	out.add ( " );\n\n}\n\n" );

}

void code::emit_errand ( const model& of, int32_t index, stock::writer& out ) {

	const model_errand& one = of.errands [ index ];

	out.add ( "\t{\n\n\t\tlathe::errand_info info;\n" );

	if ( !one.inputs.empty ( ) )
		out.add ( "\t\tlathe::errand_input inputs [ " ).number ( one.inputs.count ( ) ).add ( " ];\n" );

	out.letter ( '\n' );

	for ( int32_t i = 0; i < one.inputs.count ( ); i++ ) {

		const model_input& input = one.inputs [ i ];

		out.add ( "\t\tinputs [ " ).number ( i ).add ( " ].name = \"" ).add ( emit_called ( input.name ) ).add ( "\";\n" );
		out.add ( "\t\tinputs [ " ).number ( i ).add ( " ].kind = lathe::errand_kind::" ).add ( input.kind ).add ( ";\n" );
		out.add ( "\t\tinputs [ " ).number ( i ).add ( " ].required = " ).add ( input.required ? "true" : "false" ).add ( ";\n" );
		out.add ( "\t\tinputs [ " ).number ( i );
		emit_words ( " ].fallback = ", input.fallback, out );

	}

	stock::writer name;

	if ( !one.space.empty ( ) )
		name.add ( one.space ).add ( "::" );

	emit_words ( "\t\tinfo.name = ", emit_called ( name.add ( one.name ).take ( ) ), out );
	emit_words ( "\t\tinfo.title = ", one.title, out );
	emit_words ( "\t\tinfo.tip = ", one.tip, out );
	emit_words ( "\t\tinfo.menu = ", one.menu, out );
	emit_words ( "\t\tinfo.keys = ", one.keys, out );

	if ( !one.inputs.empty ( ) )
		out.add ( "\t\tinfo.inputs = inputs;\n\t\tinfo.input_count = " ).number ( one.inputs.count ( ) ).add ( ";\n" );

	if ( !one.parts.empty ( ) ) {

		out.add ( "\t\tconst char* const parts [ ] = { " );

		for ( int32_t i = 0; i < one.parts.count ( ); i++ )
			out.add ( i > 0 ? ", \"" : "\"" ).add ( of.types [ one.parts [ i ] ].register_name ).letter ( '"' );

		out.add ( " };\n\n\t\tinfo.parts = parts;\n\t\tinfo.part_count = " ).number ( one.parts.count ( ) ).add ( ";\n" );

	}

	out.add ( one.aims ? "\t\tinfo.aims = lathe_errand_" : one.shows ? "\t\tinfo.show = lathe_errand_" : one.parts.empty ( ) ? "\t\tinfo.run = lathe_errand_" : "\t\tinfo.build = lathe_errand_" ).number ( index ).add ( ";\n" );
	out.add ( "\t\tfine = fine && calls->errand_add ( into, &info ) >= 0;\n\n\t}\n\n" );

}

void code::emit_importer ( const model& of, int32_t index, stock::writer& out ) {

	const model_importer& one = of.importers [ index ];
	uint64_t stamp = of.stamp;

	if ( !one.version.empty ( ) )
		stamp = stock::hash_bytes ( one.version.get ( ), one.version.size ( ) );

	for ( const stock::text& ending : one.endings ) {

		out.add ( "\t{\n\n\t\tlathe::importer_info info;\n\n" );
		out.add ( "\t\tinfo.ending = \"" ).add ( ending ).add ( "\";\n" );
		out.add ( "\t\tinfo.kind = static_cast < lathe::import_kind > ( " ).number ( one.kind == "picture" ? 0 : one.kind == "model" ? 1 : one.kind == "sound" ? 2 : 3 ).add ( " );\n" );
		out.add ( "\t\tinfo.stamp = 0x" ).hex ( stamp, 16 ).add ( "ull;\n" );
		out.add ( "\t\tinfo.run = " ).add ( one.function ).add ( ";\n" );
		out.add ( "\t\tfine = fine && calls->importer_add ( into, &info ) >= 0;\n\n\t}\n\n" );

	}

}

void code::emit_glue ( const model& of, int32_t index, stock::writer& out, bool guarded ) {

	const model_system& one = of.systems [ index ];
	int32_t query = 0;

	bool parts = false;

	out.add ( "void lathe_glue_" ).number ( index ).add ( " ( lathe::context& at ) {\n\n" );

	for ( int32_t p = 0; p < one.parameters.count ( ); p++ ) {

		const model_parameter& given = one.parameters [ p ];

		if ( given.kind == parameter_kind::RESOURCE_READ || given.kind == parameter_kind::RESOURCE_WRITE )
			continue;

		out.letter ( '\t' ).add ( emit_bare ( given.type_text ) ).add ( " part_" ).number ( p ).add ( ";\n" );
		parts = true;

	}

	if ( parts )
		out.letter ( '\n' );

	for ( int32_t p = 0; p < one.parameters.count ( ); p++ ) {

		const model_parameter& given = one.parameters [ p ];

		if ( given.kind == parameter_kind::RESOURCE_READ || given.kind == parameter_kind::RESOURCE_WRITE )
			continue;

		out.add ( "\tpart_" ).number ( p ).add ( ".at = &at;\n" );

		if ( given.kind == parameter_kind::QUERY )
			out.add ( "\tpart_" ).number ( p ).add ( ".index = " ).number ( query++ ).add ( ";\n" );
		else if ( given.kind == parameter_kind::EVENTS && of.types [ given.type ].told != model_told::NOTHING )
			out.add ( "\tpart_" ).number ( p ).add ( ".queue = lathe_type_" ).number ( given.type ).add ( ";\n" );

	}

	out.add ( "\t" ).add ( one.function ).add ( " ( " );

	for ( int32_t p = 0; p < one.parameters.count ( ); p++ ) {

		const model_parameter& given = one.parameters [ p ];

		if ( p > 0 )
			out.add ( ", " );

		if ( given.kind == parameter_kind::RESOURCE_READ || given.kind == parameter_kind::RESOURCE_WRITE )
			out.add ( "lathe::resource < ::" ).add ( of.types [ given.type ].name ).add ( " > ( at, " ).add ( given.kind == parameter_kind::RESOURCE_WRITE ? "true" : "false" ).add ( " )" );
		else
			out.add ( "part_" ).number ( p );

	}

	out.add ( one.parameters.empty ( ) ? ");\n" : " );\n" );

	if ( guarded )
		out.add ( "\tlathe_guard_tell ( at );\n" );

	out.add ( "\n}\n\n" );

}

stock::text code::emit_bare ( const stock::text& type_text ) {

	int32_t first = type_text.starts ( "const " ) ? 6 : 0;
	int32_t last = type_text.size ( );

	while ( last > first && ( type_text [ last - 1 ] == '&' || type_text [ last - 1 ] == ' ' ) )
		last--;

	return type_text.part ( first, last - first );

}

const char* code::emit_kind_name ( model_kind kind ) {

	const char* names [ 18 ] = { "lathe::field_kind::BOOLEAN", "lathe::field_kind::INT8", "lathe::field_kind::INT16", "lathe::field_kind::INT32", "lathe::field_kind::INT64", "lathe::field_kind::UINT8", "lathe::field_kind::UINT16", "lathe::field_kind::UINT32", "lathe::field_kind::UINT64", "lathe::field_kind::FLOAT32", "lathe::field_kind::FLOAT64", "lathe::field_kind::ENTITY", "lathe::field_kind::TEXT", "lathe::field_kind::BUFFER", "lathe::field_kind::ASSET", "lathe::field_kind::ENUM", "lathe::field_kind::RECORD", "lathe::field_kind::LABEL" };

	return names [ static_cast < int32_t > ( kind ) % 18 ];

}

const char* code::emit_role_name ( model_role role ) {

	const char* names [ 6 ] = { "lathe::type_role::COMPONENT", "lathe::type_role::TAG", "lathe::type_role::RESOURCE", "lathe::type_role::EVENT", "lathe::type_role::VALUE", "lathe::type_role::ROW" };

	return names [ static_cast < int32_t > ( role ) % 6 ];

}

const char* code::emit_phase_name ( model_phase when ) {

	const char* names [ 8 ] = { "lathe::phase::INPUT", "lathe::phase::BEFORE_TICK", "lathe::phase::TICK", "lathe::phase::AFTER_TICK", "lathe::phase::FRAME", "lathe::phase::DRAW", "lathe::phase::BEFORE_SWAP", "lathe::phase::AFTER_SWAP" };

	return names [ static_cast < int32_t > ( when ) % 8 ];

}