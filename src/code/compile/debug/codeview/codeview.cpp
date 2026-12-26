#include "code/compile/debug/codeview/codeview.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/objects/objects.h"
#include "stock/strings/paths/paths.h"

stock::text code::codeview_path ( const stock::text& folder, const stock::text& path ) {

	stock::text own = stock::path_normalize ( path );
	stock::writer out;

	if ( !stock::path_is_absolute ( own ) )
		own = stock::path_normalize ( stock::path_join ( folder, own ) );

	for ( int32_t i = 0; i < own.size ( ); i++ )
		out.letter ( own [ i ] == '/' ? '\\' : own [ i ] );

	return out.take ( );

}

int32_t code::codeview_begin ( stock::list < uint8_t >& out, uint16_t kind ) {

	int32_t start = out.count ( );

	coff_push16 ( out, 0 );
	coff_push16 ( out, kind );
	return start;

}

void code::codeview_end ( stock::list < uint8_t >& out, int32_t start ) {

	coff_push_zeros ( out, -out.count ( ) & 3 );
	coff_put16 ( out.data ( ) + start, static_cast < uint16_t > ( out.count ( ) - start - 2 ) );

}

void code::codeview_pad ( stock::list < uint8_t >& out ) {

	for ( int32_t left = -out.count ( ) & 3; left > 0; left-- )
		out.push ( static_cast < uint8_t > ( 0xF0 | left ) );

}

void code::codeview_number ( stock::list < uint8_t >& out, int64_t value ) {

	if ( value >= 0 && value < 0x8000 ) {

		coff_push16 ( out, static_cast < uint16_t > ( value ) );

	} else if ( value == static_cast < int32_t > ( value ) ) {

		coff_push16 ( out, CODEVIEW_NUMBER_32 );
		coff_push32 ( out, static_cast < uint32_t > ( value ) );

	} else {

		coff_push16 ( out, CODEVIEW_NUMBER_64 );
		coff_push64 ( out, static_cast < uint64_t > ( value ) );

	}

}

void code::codeview_text ( stock::list < uint8_t >& out, const char* letters ) {

	out.add ( reinterpret_cast < const uint8_t* > ( letters ), stock::min ( stock::length ( letters ), CODEVIEW_MOST_NAME ) );
	out.push ( 0 );

}

uint32_t code::codeview_add ( codeview_writing& w, stock::list < uint8_t >& record ) {

	codeview_pad ( record );
	codeview_end ( record, 0 );

	stock::text key ( reinterpret_cast < const char* > ( record.data ( ) ), record.count ( ) );
	const uint32_t* found = w.known.find ( key );

	if ( found )
		return *found;

	uint32_t made = CODEVIEW_FIRST_TYPE + static_cast < uint32_t > ( w.known.count ( ) );

	w.known.set ( key, made );
	w.types.add ( record.data ( ), record.count ( ) );
	return made;

}

stock::text code::codeview_named ( const codeview_writing& w, int32_t space, const stock::text& name ) {

	stock::list < int32_t > around;
	stock::writer out;

	for ( ; space >= 0; space = w.facts->spaces [ space ].parent )
		around.push ( space );

	for ( int32_t i = around.count ( ) - 1; i >= 0; i-- ) {

		const stock::text& one = w.facts->spaces [ around [ i ] ].name;

		if ( one.empty ( ) )
			out.add ( "`anonymous namespace'" );
		else
			out.add ( one );

		if ( i > 0 || !name.empty ( ) )
			out.add ( "::" );

	}

	return out.add ( name ).take ( );

}

int64_t code::codeview_size ( const codeview_writing& w, int32_t index ) {

	const fact_type& one = w.facts->types [ index ];

	if ( one.kind == fact_kind::CONSTANT || one.kind == fact_kind::VOLATILE )
		return codeview_size ( w, one.base );

	return one.kind == fact_kind::ARRAY ? stock::max ( one.length, static_cast < int64_t > ( 0 ) ) * codeview_size ( w, one.base ) : one.size;

}

uint32_t code::codeview_plain ( const fact_type& one ) {

	const codeview_basic known [ 22 ] = {

		{ "bool", 0x30 }, { "char", 0x70 }, { "signed char", 0x10 }, { "unsigned char", 0x20 }, { "wchar_t", 0x71 }, { "char8_t", 0x7C }, { "char16_t", 0x7A }, { "char32_t", 0x7B },
		{ "short", 0x11 }, { "unsigned short", 0x21 }, { "int", 0x74 }, { "unsigned int", 0x75 }, { "long", 0x12 }, { "unsigned long", 0x22 }, { "long long", 0x13 }, { "unsigned long long", 0x23 },
		{ "__int128", 0x14 }, { "unsigned __int128", 0x24 }, { "float", 0x40 }, { "double", 0x41 }, { "long double", 0x41 }, { "std::nullptr_t", 0x103 }

	};

	for ( const codeview_basic& one_known : known )
		if ( one.name == one_known.name )
			return one_known.number;

	return CODEVIEW_VOID;

}

uint32_t code::codeview_pointer ( codeview_writing& w, const fact_type& one, uint32_t qualifiers ) {

	uint32_t to = codeview_type ( w, one.base );
	stock::list < uint8_t > made;

	if ( one.kind == fact_kind::POINTER && qualifiers == 0 && to < 0x100 )
		return to | CODEVIEW_POINTER_64;

	codeview_begin ( made, CODEVIEW_POINTER );
	coff_push32 ( made, to );
	coff_push32 ( made, qualifiers | ( one.kind == fact_kind::POINTER ? CODEVIEW_IS_POINTER : one.kind == fact_kind::REFERENCE ? CODEVIEW_IS_REFERENCE : CODEVIEW_IS_RVALUE ) );
	return codeview_add ( w, made );

}

uint32_t code::codeview_member_pointer ( codeview_writing& w, const fact_type& one ) {

	bool calls = w.facts->types [ one.base ].kind == fact_kind::CALLABLE;
	uint32_t holder = codeview_type ( w, one.holder );
	uint32_t to = calls ? codeview_method ( w, one.base, one.holder, -1, false ) : codeview_type ( w, one.base );
	int32_t parts = static_cast < int32_t > ( calls ? ( one.size - 8 ) / 4 : one.size / 4 - 1 );
	stock::list < uint8_t > made;

	codeview_begin ( made, CODEVIEW_POINTER );
	coff_push32 ( made, to );
	coff_push32 ( made, static_cast < uint32_t > ( one.size ) << CODEVIEW_POINTER_SIZE_SHIFT | ( calls ? CODEVIEW_IS_METHOD_POINTER : CODEVIEW_IS_FIELD_POINTER ) );
	coff_push32 ( made, holder );
	coff_push16 ( made, static_cast < uint16_t > ( ( calls ? 5 : 1 ) + stock::min ( parts, 3 ) ) );
	return codeview_add ( w, made );

}

uint32_t code::codeview_qualified ( codeview_writing& w, int32_t index ) {

	uint16_t qualifiers = 0;

	while ( w.facts->types [ index ].kind == fact_kind::CONSTANT || w.facts->types [ index ].kind == fact_kind::VOLATILE ) {

		qualifiers |= w.facts->types [ index ].kind == fact_kind::CONSTANT ? CODEVIEW_CONST : CODEVIEW_VOLATILE;
		index = w.facts->types [ index ].base;

	}

	const fact_type& one = w.facts->types [ index ];

	if ( one.kind == fact_kind::POINTER )
		return codeview_pointer ( w, one, ( qualifiers & CODEVIEW_CONST ? CODEVIEW_POINTER_CONST : 0 ) | ( qualifiers & CODEVIEW_VOLATILE ? CODEVIEW_POINTER_VOLATILE : 0 ) );

	uint32_t base = codeview_type ( w, index );
	stock::list < uint8_t > made;

	codeview_begin ( made, CODEVIEW_MODIFIER );
	coff_push32 ( made, base );
	coff_push16 ( made, qualifiers );
	return codeview_add ( w, made );

}

uint32_t code::codeview_arguments ( codeview_writing& w, const fact_type& one ) {

	stock::list < uint8_t > made;
	stock::list < uint32_t > given;

	for ( const fact_member& member : one.members )
		given.push ( codeview_type ( w, member.type ) );

	if ( one.variadic )
		given.push ( 0 );

	codeview_begin ( made, CODEVIEW_ARGUMENTS );
	coff_push32 ( made, static_cast < uint32_t > ( given.count ( ) ) );

	for ( uint32_t type : given )
		coff_push32 ( made, type );

	return codeview_add ( w, made );

}

uint32_t code::codeview_callable ( codeview_writing& w, const fact_type& one ) {

	uint32_t result = codeview_type ( w, one.base );
	uint32_t arguments = codeview_arguments ( w, one );
	stock::list < uint8_t > made;

	codeview_begin ( made, CODEVIEW_CALLABLE );
	coff_push32 ( made, result );
	coff_push16 ( made, 0 );
	coff_push16 ( made, static_cast < uint16_t > ( one.members.count ( ) + ( one.variadic ? 1 : 0 ) ) );
	coff_push32 ( made, arguments );
	return codeview_add ( w, made );

}

uint32_t code::codeview_method ( codeview_writing& w, int32_t callable, int32_t holder, int32_t implied, bool constructs ) {

	const fact_type& one = w.facts->types [ callable ];
	uint32_t result = codeview_type ( w, one.base );
	uint32_t arguments = codeview_arguments ( w, one );
	uint32_t inside = codeview_type ( w, holder );
	uint32_t through = implied >= 0 ? codeview_type ( w, implied ) : 0;
	stock::list < uint8_t > made;

	codeview_begin ( made, CODEVIEW_METHOD_TYPE );
	coff_push32 ( made, result );
	coff_push32 ( made, inside );
	coff_push32 ( made, through );
	made.push ( 0 );
	made.push ( constructs ? CODEVIEW_CONSTRUCTS : 0 );
	coff_push16 ( made, static_cast < uint16_t > ( one.members.count ( ) + ( one.variadic ? 1 : 0 ) ) );
	coff_push32 ( made, arguments );
	coff_push32 ( made, 0 );
	return codeview_add ( w, made );

}

uint32_t code::codeview_list ( codeview_writing& w, const stock::list < stock::list < uint8_t > >& parts ) {

	int32_t end = parts.count ( );
	uint32_t next = 0;

	do {

		int32_t first = end;
		int64_t size = 16;
		stock::list < uint8_t > made;

		while ( first > 0 && size + parts [ first - 1 ].count ( ) <= CODEVIEW_MOST_RECORD )
			size += parts [ --first ].count ( );

		codeview_begin ( made, CODEVIEW_MEMBERS );

		for ( int32_t i = first; i < end; i++ )
			made.add ( parts [ i ].data ( ), parts [ i ].count ( ) );

		if ( next != 0 ) {

			coff_push16 ( made, CODEVIEW_MORE_MEMBERS );
			coff_push16 ( made, 0 );
			coff_push32 ( made, next );

		}

		next = codeview_add ( w, made );
		end = first;

	} while ( end > 0 );

	return next;

}

void code::codeview_member ( codeview_writing& w, const fact_type& holder, const fact_member& one, stock::list < uint8_t >& out ) {

	const uint16_t kinds [ 6 ] = { CODEVIEW_FIELD, CODEVIEW_STATIC_FIELD, CODEVIEW_BASE, CODEVIEW_SHARED_BASE, CODEVIEW_FAR_SHARED_BASE, CODEVIEW_NAMED_VALUE };
	uint32_t type = one.role == fact_role::NAMED_VALUE ? 0 : codeview_type ( w, one.type );

	if ( one.bits > 0 ) {

		stock::list < uint8_t > bits;

		codeview_begin ( bits, CODEVIEW_BITS );
		coff_push32 ( bits, type );
		bits.push ( static_cast < uint8_t > ( one.bits ) );
		bits.push ( static_cast < uint8_t > ( one.bit ) );
		type = codeview_add ( w, bits );

	}

	coff_push16 ( out, kinds [ static_cast < int32_t > ( one.role ) ] );
	coff_push16 ( out, static_cast < uint16_t > ( 3 - one.access ) );

	if ( one.role == fact_role::NAMED_VALUE ) {

		codeview_number ( out, one.value );

	} else {

		coff_push32 ( out, type );

		if ( one.role == fact_role::SHARED_BASE || one.role == fact_role::FAR_SHARED_BASE ) {

			coff_push32 ( out, CODEVIEW_TABLE_OF_BASES );
			codeview_number ( out, holder.bases_at );
			codeview_number ( out, one.value );

		} else if ( one.role != fact_role::STATIC_FIELD ) {

			codeview_number ( out, one.offset );

		}

	}

	if ( one.role == fact_role::FIELD || one.role == fact_role::STATIC_FIELD || one.role == fact_role::NAMED_VALUE )
		codeview_text ( out, one.name.get ( ) );

	codeview_pad ( out );

}

uint16_t code::codeview_method_marks ( const fact_method& one ) {

	int32_t kind = 0;

	if ( one.is_virtual )
		kind = one.slot >= 0 ? one.is_pure ? CODEVIEW_NEW_PURE : CODEVIEW_NEW_VIRTUAL : one.is_pure ? CODEVIEW_PURE : CODEVIEW_VIRTUAL;
	else if ( one.implied < 0 )
		kind = CODEVIEW_STATIC;

	return static_cast < uint16_t > ( kind | ( 3 - one.access ) );

}

void code::codeview_methods ( codeview_writing& w, int32_t holder, stock::list < stock::list < uint8_t > >& out ) {

	const stock::list < fact_method >& methods = w.facts->types [ holder ].methods;
	stock::table < stock::text, int32_t > group_of;
	stock::list < stock::list < int32_t > > groups;

	for ( int32_t i = 0; i < methods.count ( ); i++ ) {

		const int32_t* found = group_of.find ( methods [ i ].name );
		int32_t group = found ? *found : groups.count ( );

		if ( !found ) {

			group_of.set ( methods [ i ].name, group );
			groups.emplace ( );

		}

		groups [ group ].push ( i );

	}

	for ( const stock::list < int32_t >& group : groups ) {

		bool alone = group.count ( ) == 1;
		stock::list < uint8_t > overloads;

		codeview_begin ( overloads, CODEVIEW_OVERLOADS );

		for ( int32_t at : group ) {

			const fact_method& one = methods [ at ];
			uint16_t marks = codeview_method_marks ( one );

			coff_push16 ( overloads, marks );
			coff_push16 ( overloads, 0 );
			coff_push32 ( overloads, codeview_method ( w, one.callable, holder, one.implied, one.is_constructor ) );

			if ( one.slot >= 0 )
				coff_push32 ( overloads, static_cast < uint32_t > ( one.slot * 8 ) );

		}

		stock::list < uint8_t >& made = out.emplace ( );

		coff_push16 ( made, alone ? CODEVIEW_ONE_METHOD : CODEVIEW_OVERLOADED );

		if ( alone ) {

			made.add ( overloads.data ( ) + 4, 2 );
			made.add ( overloads.data ( ) + 8, overloads.count ( ) - 8 );

		} else {

			coff_push16 ( made, static_cast < uint16_t > ( group.count ( ) ) );
			coff_push32 ( made, codeview_add ( w, overloads ) );

		}

		codeview_text ( made, methods [ group [ 0 ] ].name.get ( ) );
		codeview_pad ( made );

	}

}

uint32_t code::codeview_record ( codeview_writing& w, const fact_type& one, bool forward ) {

	int32_t index = static_cast < int32_t > ( &one - w.facts->types.data ( ) );
	stock::list < stock::list < uint8_t > > parts;
	stock::list < uint8_t > made;
	uint32_t table = 0;
	uint32_t fields = 0;

	if ( !forward ) {

		for ( const fact_member& member : one.members )
			codeview_member ( w, one, member, parts.emplace ( ) );

		if ( one.slots > 0 ) {

			stock::list < uint8_t > shape;
			stock::list < uint8_t > pointer;
			stock::list < uint8_t >& held = parts.emplace ( );

			codeview_begin ( shape, CODEVIEW_TABLE_SHAPE );
			coff_push16 ( shape, static_cast < uint16_t > ( one.slots ) );

			for ( int32_t i = 0; i < one.slots; i += 2 )
				shape.push ( 0x55 );

			table = codeview_add ( w, shape );
			codeview_begin ( pointer, CODEVIEW_POINTER );
			coff_push32 ( pointer, table );
			coff_push32 ( pointer, CODEVIEW_IS_POINTER );
			coff_push16 ( held, CODEVIEW_TABLE_POINTER );
			coff_push16 ( held, 0 );
			coff_push32 ( held, codeview_add ( w, pointer ) );

		}

		codeview_methods ( w, index, parts );
		fields = codeview_list ( w, parts );

	}

	codeview_begin ( made, one.is_union ? CODEVIEW_UNION : one.is_class ? CODEVIEW_CLASS : CODEVIEW_STRUCT );
	coff_push16 ( made, static_cast < uint16_t > ( stock::min ( parts.count ( ), 0xFFFF ) ) );
	coff_push16 ( made, static_cast < uint16_t > ( CODEVIEW_UNIQUE | ( forward ? CODEVIEW_FORWARD : 0 ) ) );
	coff_push32 ( made, fields );

	if ( !one.is_union ) {

		coff_push32 ( made, 0 );
		coff_push32 ( made, table );

	}

	codeview_number ( made, forward ? 0 : one.size );
	codeview_text ( made, codeview_named ( w, one.space, one.name ).get ( ) );
	codeview_text ( made, one.unique.get ( ) );
	return codeview_add ( w, made );

}

uint32_t code::codeview_choice ( codeview_writing& w, const fact_type& one ) {

	stock::list < stock::list < uint8_t > > parts;
	stock::list < uint8_t > made;

	for ( const fact_member& member : one.members )
		codeview_member ( w, one, member, parts.emplace ( ) );

	uint32_t fields = codeview_list ( w, parts );
	uint32_t base = codeview_type ( w, one.base );

	codeview_begin ( made, CODEVIEW_CHOICE );
	coff_push16 ( made, static_cast < uint16_t > ( stock::min ( parts.count ( ), 0xFFFF ) ) );
	coff_push16 ( made, CODEVIEW_UNIQUE );
	coff_push32 ( made, base );
	coff_push32 ( made, fields );
	codeview_text ( made, codeview_named ( w, one.space, one.name ).get ( ) );
	codeview_text ( made, one.unique.get ( ) );
	return codeview_add ( w, made );

}

uint32_t code::codeview_type ( codeview_writing& w, int32_t index ) {

	const fact_type& one = w.facts->types [ index ];
	uint32_t made = w.type_at [ index ];
	stock::list < uint8_t > array;

	if ( made != 0 )
		return made;

	switch ( one.kind ) {

		case fact_kind::NOTHING:

			made = CODEVIEW_VOID;
			break;

		case fact_kind::POINTER:
		case fact_kind::REFERENCE:
		case fact_kind::RVALUE:

			made = codeview_pointer ( w, one, 0 );
			break;

		case fact_kind::MEMBER_POINTER:

			made = codeview_member_pointer ( w, one );
			break;

		case fact_kind::CONSTANT:
		case fact_kind::VOLATILE:

			made = codeview_qualified ( w, index );
			break;

		case fact_kind::ARRAY:

			made = codeview_type ( w, one.base );
			codeview_begin ( array, CODEVIEW_ARRAY );
			coff_push32 ( array, made );
			coff_push32 ( array, CODEVIEW_NATURAL_64 );
			codeview_number ( array, codeview_size ( w, index ) );
			codeview_text ( array, "" );
			made = codeview_add ( w, array );
			break;

		case fact_kind::CALLABLE:

			made = codeview_callable ( w, one );
			break;

		case fact_kind::RECORD:

			made = codeview_record ( w, one, true );

			if ( one.complete )
				w.waiting.push ( index );

			break;

		case fact_kind::CHOICE:

			made = codeview_choice ( w, one );
			break;

		default:

			made = codeview_plain ( one );
			break;

	}

	w.type_at [ index ] = made;
	return made;

}

uint32_t code::codeview_whole ( codeview_writing& w, int32_t index ) {

	const fact_type& one = w.facts->types [ index ];

	if ( one.kind != fact_kind::RECORD || !one.complete )
		return codeview_type ( w, index );

	if ( w.whole_at [ index ] == 0 )
		w.whole_at [ index ] = codeview_record ( w, one, false );

	return w.whole_at [ index ];

}

uint32_t code::codeview_text_id ( codeview_writing& w, const stock::text& letters ) {

	stock::list < uint8_t > made;

	codeview_begin ( made, CODEVIEW_TEXT_ID );
	coff_push32 ( made, 0 );
	codeview_text ( made, letters.get ( ) );
	return codeview_add ( w, made );

}

uint32_t code::codeview_function_id ( codeview_writing& w, const fact_function& one ) {

	bool method = one.holder >= 0;
	uint32_t inside = method ? codeview_type ( w, one.holder ) : one.space >= 0 ? codeview_text_id ( w, codeview_named ( w, one.space, stock::text ( ) ) ) : 0;
	uint32_t type = method ? codeview_method ( w, one.callable, one.holder, one.implied, one.is_constructor ) : codeview_type ( w, one.callable );
	stock::list < uint8_t > made;

	codeview_begin ( made, method ? CODEVIEW_METHOD_ID : CODEVIEW_FUNCTION_ID );
	coff_push32 ( made, inside );
	coff_push32 ( made, type );
	codeview_text ( made, one.name.get ( ) );
	return codeview_add ( w, made );

}

int32_t code::codeview_section ( codeview_writing& w, int32_t beside ) {

	const coff_section* owner = beside > 0 ? &w.out->sections [ beside - 1 ] : nullptr;
	bool comdat = owner && ( owner->flags & COFF_LINK_COMDAT );
	int32_t made = coff_add_section ( *w.out, ".debug$S", COFF_INITIALIZED | COFF_DISCARDABLE | COFF_READ | ( comdat ? COFF_LINK_COMDAT : 0u ), 4 );
	coff_section& out = w.out->sections [ made - 1 ];

	if ( comdat ) {

		out.pick = COFF_PICK_ASSOCIATIVE;
		out.associate = beside;

	}

	coff_push32 ( out.bytes, CODEVIEW_VERSION );
	objects_section_symbol ( *w.out, made );
	return made;

}

int32_t code::codeview_open ( stock::list < uint8_t >& out, uint32_t kind ) {

	coff_push32 ( out, kind );
	coff_push32 ( out, 0 );
	return out.count ( );

}

void code::codeview_close ( stock::list < uint8_t >& out, int32_t start ) {

	coff_put32 ( out.data ( ) + start - 4, static_cast < uint32_t > ( out.count ( ) - start ) );
	coff_push_zeros ( out, -out.count ( ) & 3 );

}

void code::codeview_address ( coff_section& into, uint16_t machine, int32_t symbol, uint32_t offset ) {

	const uint16_t kinds [ 2 ] = { reaches_kinds_of ( machine ).section_relative, reaches_kinds_of ( machine ).section };

	for ( uint16_t kind : kinds ) {

		coff_relocation& made = into.relocations.emplace ( );

		made.offset = static_cast < uint32_t > ( into.bytes.count ( ) );
		made.symbol = symbol;
		made.kind = kind;

		if ( kind == kinds [ 0 ] )
			coff_push32 ( into.bytes, offset );
		else
			coff_push16 ( into.bytes, 0 );

	}

}

void code::codeview_variable ( codeview_writing& w, const fact_variable& one, stock::list < uint8_t >& out ) {

	uint32_t type = codeview_whole ( w, one.type );
	int32_t start = codeview_begin ( out, one.offset >= 0 ? CODEVIEW_FROM_REGISTER : CODEVIEW_LOCAL );

	if ( one.indirect ) {

		stock::list < uint8_t > made;

		codeview_begin ( made, CODEVIEW_POINTER );
		coff_push32 ( made, type );
		coff_push32 ( made, CODEVIEW_IS_REFERENCE );
		type = codeview_add ( w, made );

	}

	if ( one.offset >= 0 ) {

		coff_push32 ( out, static_cast < uint32_t > ( one.offset ) );
		coff_push32 ( out, type );

		if ( w.out->machine == COFF_MACHINE_ARM64 )
			coff_push16 ( out, w.based ? CODEVIEW_ARM_BASE_REGISTER : CODEVIEW_ARM_STACK_REGISTER );
		else
			coff_push16 ( out, w.based ? CODEVIEW_BASE_REGISTER : CODEVIEW_STACK_REGISTER );


	} else {

		coff_push32 ( out, type );
		coff_push16 ( out, CODEVIEW_IS_GONE | ( one.parameter ? CODEVIEW_IS_PARAMETER : 0 ) );

	}

	codeview_text ( out, one.name.get ( ) );
	codeview_end ( out, start );

}

void code::codeview_blocks ( codeview_writing& w, const fact_function& from, int32_t& at, int32_t end, coff_section& out ) {

	while ( at < from.variables.count ( ) && from.variables [ at ].first < end ) {

		int32_t first = from.variables [ at ].first;
		int32_t last = from.variables [ at ].end;

		if ( last > end )
			return;

		int32_t start = codeview_begin ( out.bytes, CODEVIEW_BLOCK );

		coff_push64 ( out.bytes, 0 );
		coff_push32 ( out.bytes, static_cast < uint32_t > ( last - first ) );
		codeview_address ( out, w.out->machine, ( *w.placed ) [ from.symbol ], static_cast < uint32_t > ( first ) );
		out.bytes.push ( 0 );
		codeview_end ( out.bytes, start );

		for ( ; at < from.variables.count ( ) && from.variables [ at ].first == first && from.variables [ at ].end == last; at++ )
			codeview_variable ( w, from.variables [ at ], out.bytes );

		codeview_blocks ( w, from, at, last, out );
		codeview_end ( out.bytes, codeview_begin ( out.bytes, CODEVIEW_END ) );

	}

}

void code::codeview_lines ( codeview_writing& w, const fact_function& one, coff_section& out ) {

	int32_t start = codeview_open ( out.bytes, CODEVIEW_LINES );
	int32_t at = 0;

	codeview_address ( out, w.out->machine, ( *w.placed ) [ one.symbol ], 0 );
	coff_push16 ( out.bytes, 0 );
	coff_push32 ( out.bytes, static_cast < uint32_t > ( w.code->functions [ one.generated ].code.bytes.count ( ) ) );

	while ( at < one.lines.count ( ) ) {

		int32_t head = out.bytes.count ( );
		int32_t file = one.lines [ at ].file;
		uint32_t count = 0;
		int32_t line = -1;

		coff_push32 ( out.bytes, w.file_at [ file ] );
		coff_push64 ( out.bytes, 0 );

		for ( ; at < one.lines.count ( ) && one.lines [ at ].file == file; at++ ) {

			if ( one.lines [ at ].line == line && at != 1 )
				continue;

			line = one.lines [ at ].line;
			count++;
			coff_push32 ( out.bytes, static_cast < uint32_t > ( one.lines [ at ].offset ) );
			coff_push32 ( out.bytes, static_cast < uint32_t > ( line ) | CODEVIEW_STATEMENT );

		}

		coff_put32 ( out.bytes.data ( ) + head + 4, count );
		coff_put32 ( out.bytes.data ( ) + head + 8, static_cast < uint32_t > ( out.bytes.count ( ) - head ) );

	}

	codeview_close ( out.bytes, start );

}

void code::codeview_function ( codeview_writing& w, const fact_function& one ) {

	const assembled_function& code = w.code->functions [ one.generated ].code;
	int32_t symbol = ( *w.placed ) [ one.symbol ];
	uint32_t number = codeview_function_id ( w, one );
	coff_section& out = w.out->sections [ codeview_section ( w, w.out->symbols [ symbol ].section ) - 1 ];
	int32_t size = code.bytes.count ( );
	int32_t body = one.lines.count ( ) > 1 ? one.lines [ 1 ].offset : 0;
	int32_t saved = 0;
	int32_t at = 0;
	int64_t depth = 8;
	stock::text name = one.name;

	if ( one.holder >= 0 )
		name = stock::writer ( ).add ( w.facts->types [ one.holder ].name ).add ( "::" ).add ( one.name ).take ( );

	for ( const encoded_move& move : code.moves ) {

		saved += move.move == frame_move::PUSHED ? 8 : 0;
		depth = stock::max ( depth, move.depth );

	}

	int32_t symbols = codeview_open ( out.bytes, CODEVIEW_SYMBOLS );
	int32_t start = codeview_begin ( out.bytes, w.module->symbols [ one.symbol ].local ? CODEVIEW_LOCAL_FUNCTION : CODEVIEW_GLOBAL_FUNCTION );

	coff_push_zeros ( out.bytes, 12 );
	coff_push32 ( out.bytes, static_cast < uint32_t > ( size ) );
	coff_push32 ( out.bytes, static_cast < uint32_t > ( body ) );
	coff_push32 ( out.bytes, static_cast < uint32_t > ( size ) );
	coff_push32 ( out.bytes, number );
	codeview_address ( out, w.out->machine, symbol, 0 );
	out.bytes.push ( 0 );
	codeview_text ( out.bytes, codeview_named ( w, one.space, name ).get ( ) );
	codeview_end ( out.bytes, start );
	start = codeview_begin ( out.bytes, CODEVIEW_FRAME );
	coff_push32 ( out.bytes, static_cast < uint32_t > ( depth - 8 - saved ) );
	coff_push64 ( out.bytes, 0 );
	coff_push32 ( out.bytes, static_cast < uint32_t > ( saved ) );
	coff_push32 ( out.bytes, 0 );
	coff_push16 ( out.bytes, 0 );
	coff_push32 ( out.bytes, code.based ? CODEVIEW_BASE_FRAME : CODEVIEW_STACK_FRAME );
	w.based = code.based;
	codeview_end ( out.bytes, start );

	for ( ; at < one.variables.count ( ) && one.variables [ at ].first == 0 && one.variables [ at ].end == size; at++ )
		codeview_variable ( w, one.variables [ at ], out.bytes );

	codeview_blocks ( w, one, at, size, out );
	codeview_end ( out.bytes, codeview_begin ( out.bytes, CODEVIEW_FUNCTION_END ) );
	codeview_close ( out.bytes, symbols );
	codeview_lines ( w, one, out );

}

void code::codeview_global ( codeview_writing& w, const fact_global& one, coff_section& out ) {

	const ir_symbol& named = w.module->symbols [ one.symbol ];
	bool thread = named.kind == ir_symbol_kind::THREAD;
	stock::text name = one.name;

	if ( one.holder >= 0 )
		name = stock::writer ( ).add ( w.facts->types [ one.holder ].name ).add ( "::" ).add ( one.name ).take ( );

	uint32_t type = codeview_whole ( w, one.type );
	int32_t start = codeview_begin ( out.bytes, thread ? named.local ? CODEVIEW_LOCAL_THREAD : CODEVIEW_GLOBAL_THREAD : named.local ? CODEVIEW_LOCAL_DATA : CODEVIEW_GLOBAL_DATA );

	coff_push32 ( out.bytes, type );
	codeview_address ( out, w.out->machine, ( *w.placed ) [ one.symbol ], 0 );
	codeview_text ( out.bytes, codeview_named ( w, one.space, name ).get ( ) );
	codeview_end ( out.bytes, start );

}

void code::codeview_files ( codeview_writing& w, stock::list < uint8_t >& names, stock::list < uint8_t >& files ) {

	names.push ( 0 );

	for ( const fact_file& one : w.facts->files ) {

		stock::text path = codeview_path ( w.facts->folder, one.path );

		w.file_at.push ( static_cast < uint32_t > ( files.count ( ) ) );
		coff_push32 ( files, static_cast < uint32_t > ( names.count ( ) ) );
		files.push ( one.renamed ? 0 : SHA256_SIZE );
		files.push ( one.renamed ? CODEVIEW_NO_DIGEST : CODEVIEW_SHA256 );
		files.add ( one.digest, one.renamed ? 0 : SHA256_SIZE );
		coff_push_zeros ( files, -files.count ( ) & 3 );
		names.add ( reinterpret_cast < const uint8_t* > ( path.get ( ) ), path.size ( ) + 1 );

	}

}

void code::codeview_unit ( codeview_writing& w, int32_t section ) {

	stock::list < uint8_t > build;
	uint32_t said [ 5 ] = { codeview_text_id ( w, w.facts->folder ), codeview_text_id ( w, stock::text ( CODEVIEW_COMMAND ) ), codeview_text_id ( w, w.facts->files [ 0 ].path ), codeview_text_id ( w, stock::text ( ) ), codeview_text_id ( w, stock::text ( ) ) };

	codeview_begin ( build, CODEVIEW_BUILD );
	coff_push16 ( build, 5 );

	for ( uint32_t one : said )
		coff_push32 ( build, one );

	uint32_t number = codeview_add ( w, build );
	coff_section& out = w.out->sections [ section - 1 ];
	int32_t symbols = codeview_open ( out.bytes, CODEVIEW_SYMBOLS );
	int32_t start = codeview_begin ( out.bytes, CODEVIEW_OBJECT_NAME );

	coff_push32 ( out.bytes, 0 );
	codeview_text ( out.bytes, w.out->path.get ( ) );
	codeview_end ( out.bytes, start );
	start = codeview_begin ( out.bytes, CODEVIEW_COMPILER );
	coff_push32 ( out.bytes, CODEVIEW_LANGUAGE_CPP );
	coff_push16 ( out.bytes, w.out->machine == COFF_MACHINE_ARM64 ? CODEVIEW_MACHINE_ARM64 : CODEVIEW_MACHINE_X64 );

	for ( int32_t part = 0; part < 8; part++ )
		coff_push16 ( out.bytes, part % 4 == 0 ? 1 : 0 );

	codeview_text ( out.bytes, CODEVIEW_PRODUCER );
	codeview_end ( out.bytes, start );
	start = codeview_begin ( out.bytes, CODEVIEW_BUILD_INFO );
	coff_push32 ( out.bytes, number );
	codeview_end ( out.bytes, start );

	for ( const fact_global& one : w.facts->globals )
		if ( ( w.out->sections [ w.out->symbols [ ( *w.placed ) [ one.symbol ] ].section - 1 ].flags & COFF_LINK_COMDAT ) == 0 )
			codeview_global ( w, one, out );

	codeview_close ( out.bytes, symbols );

}

void code::codeview_write ( const unit_facts& facts, const generated_unit& code, const ir_module& module, const stock::list < int32_t >& placed, coff_object& out ) {

	codeview_writing w;
	stock::list < uint8_t > names;
	stock::list < uint8_t > files;

	w.facts = &facts;
	w.code = &code;
	w.module = &module;
	w.placed = &placed;
	w.out = &out;
	w.type_at.fill ( facts.types.count ( ), 0 );
	w.whole_at.fill ( facts.types.count ( ), 0 );
	codeview_files ( w, names, files );

	int32_t unit = codeview_section ( w, 0 );

	codeview_unit ( w, unit );

	for ( const fact_function& one : facts.functions )
		codeview_function ( w, one );

	for ( const fact_global& one : facts.globals ) {

		int32_t beside = out.symbols [ placed [ one.symbol ] ].section;

		if ( ( out.sections [ beside - 1 ].flags & COFF_LINK_COMDAT ) == 0 )
			continue;

		coff_section& own = out.sections [ codeview_section ( w, beside ) - 1 ];
		int32_t symbols = codeview_open ( own.bytes, CODEVIEW_SYMBOLS );

		codeview_global ( w, one, own );
		codeview_close ( own.bytes, symbols );

	}

	for ( int32_t i = 0; i < w.waiting.count ( ); i++ )
		codeview_whole ( w, w.waiting [ i ] );

	coff_section& last = out.sections [ unit - 1 ];
	int32_t start = codeview_open ( last.bytes, CODEVIEW_FILES );

	last.bytes.add ( files.data ( ), files.count ( ) );
	codeview_close ( last.bytes, start );
	start = codeview_open ( last.bytes, CODEVIEW_NAMES );
	last.bytes.add ( names.data ( ), names.count ( ) );
	codeview_close ( last.bytes, start );

	int32_t section = coff_add_section ( out, ".debug$T", COFF_INITIALIZED | COFF_DISCARDABLE | COFF_READ, 4 );

	coff_push32 ( out.sections [ section - 1 ].bytes, CODEVIEW_VERSION );
	out.sections [ section - 1 ].bytes.add ( w.types.data ( ), w.types.count ( ) );
	objects_section_symbol ( out, section );

	for ( int32_t i = unit - 1; i < out.sections.count ( ); i++ )
		out.sections [ i ].size = out.sections [ i ].bytes.count ( );

}