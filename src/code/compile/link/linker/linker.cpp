#include "code/compile/link/linker/linker.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/layout/layout.h"
#include "code/compile/link/elf_image/elf_image.h"
#include "code/compile/link/elf_shared/elf_shared.h"
#include "code/compile/link/image/image.h"
#include "code/compile/link/map/map.h"
#include "code/compile/link/objects/objects.h"
#include "code/compile/link/pdb/database/database.h"
#include "os/files/files/files.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"

bool code::link_image ( const stock::list < coff_object >& objects, const link_options& options, stock::list < uint8_t >& out, problems& report ) {

	link_state s;
	bool fine = true;

	s.options = options;
	s.report = &report;

	for ( const coff_object& one : objects ) {

		coff_object copy = one;

		fine = link_add_object ( s, stock::move ( copy ), one.path ) && fine;

	}

	for ( const stock::text& library : options.libraries ) {

		stock::text found;

		if ( !link_find_library ( s, library, found ) ) {

			link_problem ( s, stock::writer ( ).add ( "cannot find library " ).add ( library ) );
			fine = false;

			continue;

		}

		fine = link_add_file ( s, found ) && fine;

	}

	fine = fine && link_run ( s, out );
	link_release ( s );

	return fine;

}

bool code::link_files ( const stock::list < stock::text >& paths, const link_options& options, stock::list < uint8_t >& out, problems& report ) {

	link_state s;
	bool fine = true;

	s.options = options;
	s.report = &report;

	for ( const stock::text& path : paths )
		fine = link_add_file ( s, path ) && fine;

	for ( const stock::text& library : options.libraries ) {

		stock::text found;

		if ( !link_find_library ( s, library, found ) ) {

			link_problem ( s, stock::writer ( ).add ( "cannot find library " ).add ( library ) );
			fine = false;

			continue;

		}

		fine = link_add_file ( s, found ) && fine;

	}

	fine = fine && link_run ( s, out );
	link_release ( s );

	return fine;

}

void code::link_release ( link_state& s ) {

	for ( link_input* one : s.inputs )
		stock::destroy ( one );

	for ( archive_file* one : s.archives )
		stock::destroy ( one );

	for ( link_shared* one : s.shared )
		stock::destroy ( one );

	s.inputs.clear ( );
	s.archives.clear ( );
	s.shared.clear ( );

}

void code::link_problem ( link_state& s, const stock::writer& message ) {

	s.errors++;

	if ( s.report && s.errors <= LINK_MOST_ERRORS )
		s.report->add ( problem_level::ERROR, s.options.output.get ( ), 0, 0, message );

}

stock::text code::link_lower ( const stock::text& from ) {

	stock::writer out;

	for ( int32_t i = 0; i < from.size ( ); i++ )
		out.letter ( stock::lower ( from [ i ] ) );

	return out.take ( );

}

bool code::link_add_file ( link_state& s, const stock::text& path ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		link_problem ( s, stock::writer ( ).add ( "cannot read " ).add ( path ) );

		return false;

	}

	if ( archive_is ( bytes.data ( ), bytes.count ( ) ) )
		return link_add_archive ( s, bytes, path );

	if ( link_is_arm_linux ( s ) && stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ).starts ( LINK_SCRIPT ) )
		return link_add_script ( s, bytes, path );

	if ( s.options.system == os::system_kind::LINUX && elf_shared_is ( bytes.data ( ), bytes.count ( ) ) && coff_get16 ( bytes.data ( ) + 18 ) != reaches_elf_machine ( reaches_machine_of ( s.options.processor ) ) ) {

		link_problem ( s, stock::writer ( ).add ( path ).add ( " is a library for another processor" ) );

		return false;

	}

	if ( s.options.system == os::system_kind::LINUX && elf_shared_is ( bytes.data ( ), bytes.count ( ) ) )
		return link_add_shared ( s, bytes, path );

	coff_object object;
	stock::writer why;

	if ( !objects_read ( bytes.data ( ), bytes.count ( ), path.get ( ), object, why ) ) {

		link_problem ( s, stock::writer ( ).add ( path ).add ( ": " ).add ( why.get ( ), why.size ( ) ) );

		return false;

	}

	return link_add_object ( s, stock::move ( object ), path );

}

bool code::link_is_arm_linux ( const link_state& s ) {

	return s.options.system == os::system_kind::LINUX && s.options.processor == os::processor_kind::ARM64;

}

bool code::link_add_script ( link_state& s, const stock::list < uint8_t >& bytes, const stock::text& path ) {

	int32_t at = 0;
	bool fine = true;
	bool files = false;

	while ( at < bytes.count ( ) ) {

		int32_t start = at;

		if ( bytes [ at ] == '/' && at + 1 < bytes.count ( ) && bytes [ at + 1 ] == '*' ) {

			while ( at + 1 < bytes.count ( ) && ( bytes [ at ] != '*' || bytes [ at + 1 ] != '/' || at < start + 2 ) )
				at++;

			at += 2;

			continue;

		}

		if ( bytes [ at ] <= ' ' || bytes [ at ] == '(' || bytes [ at ] == ')' || bytes [ at ] == ',' ) {

			files = files && bytes [ at ] != ')';
			at++;

			continue;

		}

		while ( at < bytes.count ( ) && bytes [ at ] > ' ' && bytes [ at ] != '(' && bytes [ at ] != ')' && bytes [ at ] != ',' )
			at++;

		stock::text word ( reinterpret_cast < const char* > ( bytes.data ( ) ) + start, at - start );
		stock::text found;

		if ( word == "GROUP" || word == "INPUT" || word == "AS_NEEDED" ) {

			files = true;

			continue;

		}

		if ( !files )
			continue;

		if ( word.starts ( "-l" ) )
			word = word.part ( 2, word.size ( ) - 2 );

		if ( !link_find_library ( s, word, found ) ) {

			link_problem ( s, stock::writer ( ).add ( path ).add ( " asks for " ).add ( word ).add ( ", which is not there" ) );
			fine = false;

			continue;

		}

		fine = link_add_file ( s, found ) && fine;

	}

	return fine;

}

bool code::link_add_archive ( link_state& s, stock::list < uint8_t >& bytes, const stock::text& path ) {

	stock::text lowered = link_lower ( path );

	for ( const archive_file* one : s.archives )
		if ( link_lower ( one->path ) == lowered )
			return true;

	archive_file* made = stock::create < archive_file > ( stock::memory_tag::CODE );
	stock::writer why;

	if ( !archive_read ( bytes, path.get ( ), *made, why ) ) {

		link_problem ( s, stock::writer ( ).add ( path ).add ( ": " ).add ( why.get ( ), why.size ( ) ) );
		stock::destroy ( made );

		return false;

	}

	s.archives.push ( made );

	return true;

}

bool code::link_add_shared ( link_state& s, const stock::list < uint8_t >& bytes, const stock::text& path ) {

	link_shared* made = stock::create < link_shared > ( stock::memory_tag::CODE );
	stock::writer why;

	if ( !elf_shared_read ( bytes.data ( ), bytes.count ( ), path, *made, why ) ) {

		link_problem ( s, stock::writer ( ).add ( path ).add ( ": " ).add ( why.get ( ), why.size ( ) ) );
		stock::destroy ( made );

		return false;

	}

	for ( const link_shared* one : s.shared ) {

		if ( one->name != made->name )
			continue;

		stock::destroy ( made );

		return true;

	}

	s.shared.push ( made );

	return true;

}

void code::link_take_shared ( link_state& s, int32_t global ) {

	stock::text name = s.globals [ global ].name;

	for ( const link_shared* one : s.shared ) {

		const link_shared_kind* kind = one->names.find ( name );

		if ( !kind )
			continue;

		if ( *kind != link_shared_kind::CODE && !link_is_arm_linux ( s ) ) {

			link_problem ( s, stock::writer ( ).add ( name ).add ( " is data in " ).add ( one->name ).add ( "; only functions can be used from a shared library" ) );

			return;

		}

		import_entry entry;

		entry.symbol = name;
		entry.name = name;
		entry.dll = one->name;

		if ( *kind == link_shared_kind::CODE ) {

			link_add_import ( s, entry );

			return;

		}

		entry.kind = ARCHIVES_IMPORT_DATA;

		int32_t made = link_add_import ( s, entry );

		s.imports [ made ].thread = *kind == link_shared_kind::THREAD;
		s.globals [ global ].import = made;
		s.globals [ global ].thunk = false;

		return;

	}

}

bool code::link_find_library ( link_state& s, const stock::text& name, stock::text& found ) {

	stock::text wanted = name;

	if ( stock::path_extension ( wanted ).empty ( ) )
		wanted = s.options.system == os::system_kind::LINUX ? stock::writer ( ).add ( "lib" ).add ( name ).add ( ".a" ).take ( ) : stock::writer ( ).add ( name ).add ( ".lib" ).take ( );

	if ( os::file_exists ( wanted ) && !os::file_is_folder ( wanted ) ) {

		found = wanted;

		return true;

	}

	if ( stock::path_is_absolute ( wanted ) )
		return false;

	if ( link_is_arm_linux ( s ) && wanted.ends ( ".a" ) && stock::path_extension ( name ).empty ( ) ) {

		stock::text loaded = stock::writer ( ).add ( "lib" ).add ( name ).add ( ".so" ).take ( );

		for ( const stock::text& folder : s.options.library_folders ) {

			for ( int32_t i = 0; i < 2; i++ ) {

				stock::text joined = stock::path_join ( folder, i == 0 ? loaded : wanted );

				if ( os::file_exists ( joined ) && !os::file_is_folder ( joined ) ) {

					found = joined;

					return true;

				}

			}

		}

		return false;

	}

	for ( const stock::text& folder : s.options.library_folders ) {

		stock::text joined = stock::path_join ( folder, wanted );

		if ( os::file_exists ( joined ) && !os::file_is_folder ( joined ) ) {

			found = joined;

			return true;

		}

	}

	return false;

}

bool code::link_add_object ( link_state& s, coff_object&& object, const stock::text& from ) {

	if ( object.machine != reaches_machine_of ( s.options.processor ) && object.machine != COFF_MACHINE_UNKNOWN ) {

		link_problem ( s, stock::writer ( ).add ( from ).add ( s.options.processor == os::processor_kind::ARM64 ? " is not an ARM64 object" : " is not an x86-64 object" ) );

		return false;

	}

	if ( object.system != s.options.system ) {

		link_problem ( s, stock::writer ( ).add ( from ).add ( object.system == os::system_kind::LINUX ? " is an object for Linux" : " is an object for Windows" ).add ( ", not for the system this is linked for" ) );
		return false;

	}

	link_input* made = stock::create < link_input > ( stock::memory_tag::CODE );
	int32_t index = s.inputs.count ( );

	made->object = stock::move ( object );
	made->from = from;
	made->kept.fill ( made->object.sections.count ( ), 1 );
	made->globals.fill ( made->object.symbols.count ( ), -1 );
	made->pieces.fill ( made->object.sections.count ( ), -1 );
	made->followers.resize ( made->object.sections.count ( ) );
	s.inputs.push ( made );

	for ( int32_t k = 0; k < made->object.sections.count ( ); k++ ) {

		const coff_section& one = made->object.sections [ k ];

		if ( one.pick == COFF_PICK_ASSOCIATIVE && one.associate > 0 && one.associate <= made->object.sections.count ( ) )
			made->followers [ one.associate - 1 ].push ( k );

		if ( ( one.flags & COFF_LINK_INFO ) && one.name == ".drectve" )
			link_directives ( s, stock::text ( reinterpret_cast < const char* > ( one.bytes.data ( ) ), one.bytes.count ( ) ) );

		if ( one.name == COFF_FRAMES )
			made->kept [ k ] = 0;

	}

	link_comdats ( s, index );
	link_symbols ( s, index );

	return true;

}

void code::link_directives ( link_state& s, const stock::text& text ) {

	int32_t at = 0;

	while ( at < text.size ( ) ) {

		while ( at < text.size ( ) && ( text [ at ] == ' ' || text [ at ] == '\t' || text [ at ] == '\r' || text [ at ] == '\n' || text [ at ] == 0 ) )
			at++;

		stock::writer token;
		bool quoted = false;

		while ( at < text.size ( ) && ( quoted || ( text [ at ] != ' ' && text [ at ] != '\t' && text [ at ] != '\r' && text [ at ] != '\n' && text [ at ] != 0 ) ) ) {

			if ( text [ at ] == '"' )
				quoted = !quoted;
			else
				token.letter ( text [ at ] );

			at++;

		}

		stock::text one = token.take ( );

		if ( one.size ( ) < 2 || ( one [ 0 ] != '/' && one [ 0 ] != '-' ) )
			continue;

		int32_t colon = one.find ( ":" );
		stock::text option = link_lower ( one.part ( 1, ( colon < 0 ? one.size ( ) : colon ) - 1 ) );
		stock::text value = colon < 0 ? stock::text ( ) : one.part ( colon + 1, one.size ( ) - colon - 1 );

		if ( option == "export" ) {

			link_export_spec ( s, value );

		} else if ( option == "include" ) {

			s.includes.push ( value );

		} else if ( option == "alternatename" ) {

			int32_t equal = value.find ( "=" );

			if ( equal > 0 ) {

				s.alternate_from.push ( value.part ( 0, equal ) );
				s.alternate_to.push ( value.part ( equal + 1, value.size ( ) - equal - 1 ) );

			}

		} else if ( option == "defaultlib" ) {

			if ( !s.options.default_libraries || value.empty ( ) )
				continue;

			stock::text lowered = link_lower ( value );
			bool seen = false;

			for ( const stock::text& known : s.default_libraries )
				seen = seen || link_lower ( known ) == lowered;

			if ( !seen )
				s.default_libraries.push ( value );

		} else if ( option == "nodefaultlib" ) {

			if ( value.empty ( ) )
				s.options.default_libraries = false;

		}

	}

}

void code::link_export_asked ( link_state& s ) {

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		const link_global one = s.globals [ g ];

		if ( one.input < 0 || one.symbol < 0 || one.import >= 0 || one.absolute )
			continue;

		const coff_object& object = s.inputs [ one.input ]->object;
		int32_t section = object.symbols [ one.symbol ].section - 1;
		bool asked = false;

		if ( section < 0 || section >= object.sections.count ( ) || object.sections [ section ].name.starts ( ".tls" ) )
			continue;

		for ( const link_shared* library : s.shared )
			asked = asked || library->names.has ( one.name ) || library->asked.has ( one.name );

		for ( const link_export& made : s.exports )
			asked = asked && made.name != one.name;

		if ( !asked )
			continue;

		link_export& made = s.exports.emplace ( );

		made.name = one.name;
		made.target = one.name;
		made.data = ( object.sections [ section ].flags & ( COFF_CODE | COFF_EXECUTE ) ) == 0;
		s.globals [ g ].wanted = true;

	}

}

void code::link_export_spec ( link_state& s, const stock::text& spec ) {

	link_export made;
	int32_t comma = spec.find ( "," );
	stock::text head = comma < 0 ? spec : spec.part ( 0, comma );
	int32_t equal = head.find ( "=" );

	made.name = equal < 0 ? head : head.part ( 0, equal );
	made.target = equal < 0 ? head : head.part ( equal + 1, head.size ( ) - equal - 1 );

	while ( comma >= 0 ) {

		int32_t next = spec.find ( ",", comma + 1 );
		stock::text part = link_lower ( spec.part ( comma + 1, ( next < 0 ? spec.size ( ) : next ) - comma - 1 ) );

		if ( part == "data" )
			made.data = true;
		else if ( part == "private" )
			made.hidden = true;
		else if ( part == "noname" )
			made.nameless = true;
		else if ( part.size ( ) > 1 && part [ 0 ] == '@' ) {

			int32_t ordinal = 0;

			for ( int32_t i = 1; i < part.size ( ) && part [ i ] >= '0' && part [ i ] <= '9'; i++ )
				ordinal = ordinal * 10 + ( part [ i ] - '0' );

			made.ordinal = ordinal > 0 && ordinal < 65536 ? ordinal : 0;

		}

		comma = next;

	}

	if ( made.name.empty ( ) || made.target.empty ( ) )
		return;

	for ( const link_export& one : s.exports )
		if ( one.name == made.name )
			return;

	s.exports.push ( stock::move ( made ) );

}

int32_t code::link_global_of ( link_state& s, const stock::text& name ) {

	const int32_t* found = s.named.find ( name );

	if ( found )
		return *found;

	link_global& made = s.globals.emplace ( );

	made.name = name;
	s.named.set ( name, s.globals.count ( ) - 1 );

	return s.globals.count ( ) - 1;

}

bool code::link_defined ( const link_global& one ) {

	return one.input >= 0 || one.import >= 0 || one.piece >= 0 || one.absolute || one.image_base;

}

bool code::link_section_symbol ( const coff_object& object, int32_t section, int32_t& symbol ) {

	for ( int32_t j = 0; j < object.symbols.count ( ); j++ ) {

		const coff_symbol& one = object.symbols [ j ];

		if ( one.section == section + 1 && !one.definition && one.storage != COFF_STORAGE_FILE ) {

			symbol = j;

			return true;

		}

	}

	return false;

}

void code::link_comdats ( link_state& s, int32_t input ) {

	link_input& in = *s.inputs [ input ];
	stock::list < int32_t > comdat_symbol;

	comdat_symbol.fill ( in.object.sections.count ( ), -1 );

	for ( int32_t j = 0; j < in.object.symbols.count ( ); j++ ) {

		const coff_symbol& one = in.object.symbols [ j ];

		if ( one.section > 0 && !one.definition && comdat_symbol [ one.section - 1 ] < 0 )
			comdat_symbol [ one.section - 1 ] = j;

	}

	auto discard = [ & ] ( link_input& owner, int32_t section, auto& again ) -> void {

		if ( !owner.kept [ section ] )
			return;

		owner.kept [ section ] = 0;

		for ( int32_t follower : owner.followers [ section ] )
			again ( owner, follower, again );

	};

	for ( int32_t k = 0; k < in.object.sections.count ( ); k++ ) {

		const coff_section& one = in.object.sections [ k ];

		if ( ( one.flags & COFF_LINK_COMDAT ) == 0 || one.pick == COFF_PICK_ASSOCIATIVE || comdat_symbol [ k ] < 0 )
			continue;

		const coff_symbol& leader = in.object.symbols [ comdat_symbol [ k ] ];

		if ( !coff_is_global ( leader ) )
			continue;

		int32_t g = link_global_of ( s, leader.name );
		link_global& known = s.globals [ g ];

		if ( !link_defined ( known ) )
			continue;

		if ( !known.comdat || known.input < 0 ) {

			link_problem ( s, stock::writer ( ).add ( leader.name ).add ( " is defined in both " ).add ( known.input >= 0 ? s.inputs [ known.input ]->from : stock::text ( "the linker" ) ).add ( " and " ).add ( in.from ) );
			discard ( in, k, discard );

			continue;

		}

		if ( one.pick == COFF_PICK_NO_DUPLICATES ) {

			link_problem ( s, stock::writer ( ).add ( leader.name ).add ( " may be defined only once but is defined in both " ).add ( s.inputs [ known.input ]->from ).add ( " and " ).add ( in.from ) );
			discard ( in, k, discard );

			continue;

		}

		link_input& before = *s.inputs [ known.input ];
		int32_t old_section = before.object.symbols [ known.symbol ].section - 1;

		if ( one.pick == COFF_PICK_LARGEST && old_section >= 0 && one.size > before.object.sections [ old_section ].size ) {

			discard ( before, old_section, discard );
			known.input = -1;
			known.symbol = -1;
			known.comdat = false;

			continue;

		}

		discard ( in, k, discard );

	}

	for ( int32_t k = 0; k < in.object.sections.count ( ); k++ ) {

		int32_t walk = k;

		for ( int32_t step = 0; step < 64 && in.object.sections [ walk ].pick == COFF_PICK_ASSOCIATIVE && in.object.sections [ walk ].associate > 0; step++ )
			walk = in.object.sections [ walk ].associate - 1;

		if ( walk != k && !in.kept [ walk ] )
			in.kept [ k ] = 0;

	}

}

void code::link_symbols ( link_state& s, int32_t input ) {

	link_input& in = *s.inputs [ input ];

	for ( int32_t j = 0; j < in.object.symbols.count ( ); j++ ) {

		const coff_symbol& one = in.object.symbols [ j ];

		if ( !coff_is_global ( one ) )
			continue;

		int32_t g = link_global_of ( s, one.name );
		link_global& known = s.globals [ g ];

		in.globals [ j ] = g;

		if ( one.storage == COFF_STORAGE_WEAK_EXTERNAL && one.section == COFF_UNDEFINED ) {

			if ( known.weak_input < 0 && one.fallback >= 0 ) {

				known.weak_input = input;
				known.weak_symbol = one.fallback;

			}

			if ( known.user < 0 )
				known.user = input;

			continue;

		}

		if ( one.section == COFF_UNDEFINED ) {

			if ( one.value > 0 && static_cast < int64_t > ( one.value ) > known.common )
				known.common = one.value;

			if ( known.user < 0 )
				known.user = input;

			continue;

		}

		if ( one.section > 0 && !in.kept [ one.section - 1 ] )
			continue;

		if ( link_defined ( known ) ) {

			if ( known.input == input && known.symbol == j )
				continue;

			bool both_comdat = known.comdat && one.section > 0 && ( in.object.sections [ one.section - 1 ].flags & COFF_LINK_COMDAT );

			if ( !both_comdat && known.import < 0 )
				link_problem ( s, stock::writer ( ).add ( one.name ).add ( " is defined in both " ).add ( known.input >= 0 ? s.inputs [ known.input ]->from : stock::text ( "the linker" ) ).add ( " and " ).add ( in.from ) );

			continue;

		}

		known.input = input;
		known.symbol = j;
		known.import = -1;
		known.absolute = false;
		known.comdat = one.section > 0 && ( in.object.sections [ one.section - 1 ].flags & COFF_LINK_COMDAT ) != 0;

	}

}

int32_t code::link_add_import ( link_state& s, const import_entry& entry ) {

	stock::writer key;

	key.add ( link_lower ( entry.dll ) ).letter ( '!' );

	if ( entry.by_ordinal )
		key.letter ( '#' ).number ( entry.hint );
	else
		key.add ( entry.name );

	stock::text spelled = key.take ( );
	const int32_t* found = s.imported.find ( spelled );
	int32_t index = found ? *found : -1;

	if ( index < 0 ) {

		link_import& made = s.imports.emplace ( );
		stock::text library = link_lower ( entry.dll );
		int32_t owner = -1;

		index = s.imports.count ( ) - 1;
		made.dll = entry.dll;
		made.name = entry.name;
		made.hint = entry.hint;
		made.by_ordinal = entry.by_ordinal;
		made.code = entry.kind == ARCHIVES_IMPORT_CODE;
		s.imported.set ( spelled, index );

		for ( int32_t l = 0; l < s.libraries.count ( ) && owner < 0; l++ )
			if ( link_lower ( s.libraries [ l ].name ) == library )
				owner = l;

		if ( owner < 0 ) {

			link_library& added = s.libraries.emplace ( );

			added.name = entry.dll;
			owner = s.libraries.count ( ) - 1;

		}

		s.libraries [ owner ].imports.push ( index );
		s.imports [ index ].library = owner;

	}

	link_global& address = s.globals [ link_global_of ( s, stock::writer ( ).add ( "__imp_" ).add ( entry.symbol ).take ( ) ) ];

	if ( !link_defined ( address ) ) {

		address.import = index;
		address.thunk = false;

	}

	if ( entry.kind == ARCHIVES_IMPORT_CODE ) {

		link_global& thunk = s.globals [ link_global_of ( s, entry.symbol ) ];

		if ( !link_defined ( thunk ) ) {

			thunk.import = index;
			thunk.thunk = true;

		}

	}

	return index;

}

bool code::link_load_member ( link_state& s, int32_t archive, int32_t member ) {

	archive_file& from = *s.archives [ archive ];
	archive_member& one = from.members [ member ];
	const uint8_t* bytes = from.bytes.data ( ) + one.offset;
	stock::writer why;
	stock::text named = stock::writer ( ).add ( from.path ).letter ( '(' ).add ( one.name ).letter ( ')' ).take ( );

	one.loaded = true;

	if ( coff_is_import ( bytes, one.size ) ) {

		import_entry entry;

		if ( !import_read ( bytes, one.size, entry, why ) ) {

			link_problem ( s, stock::writer ( ).add ( named ).add ( ": " ).add ( why.get ( ), why.size ( ) ) );

			return false;

		}

		link_add_import ( s, entry );

		return true;

	}

	coff_object object;

	if ( !objects_read ( bytes, one.size, named.get ( ), object, why ) ) {

		link_problem ( s, stock::writer ( ).add ( named ).add ( ": " ).add ( why.get ( ), why.size ( ) ) );

		return false;

	}

	return link_add_object ( s, stock::move ( object ), named );

}

bool code::link_open_defaults ( link_state& s ) {

	bool opened = false;

	while ( s.opened_libraries.count ( ) < s.default_libraries.count ( ) ) {

		stock::text name = s.default_libraries [ s.opened_libraries.count ( ) ];
		stock::text found;

		s.opened_libraries.push ( name );

		if ( link_find_library ( s, name, found ) && link_add_file ( s, found ) )
			opened = true;

	}

	return opened;

}

bool code::link_starts_globals ( const link_state& s ) {

	for ( const link_input* in : s.inputs )
		for ( const coff_section& one : in->object.sections )
			if ( one.name.starts ( LINK_STARTERS ) )
				return true;

	return s.named.has ( "DllMain" );

}

bool code::link_shares ( const link_state& s, const stock::text& name ) {

	for ( const link_shared* one : s.shared )
		if ( one->names.has ( name ) )
			return true;

	return false;

}

void code::link_open_system ( link_state& s ) {

	const char* names [ 5 ] = { "stdc++", "m", "gcc_s", "gcc", "c" };
	const coff_object* runtime = s.options.runtime;

	s.options.runtime = nullptr;
	link_pull ( s );

	if ( s.options.default_libraries && link_needs_system_runtime ( s ) ) {

		for ( const char* name : names ) {

			stock::text found;

			if ( link_find_library ( s, stock::text ( name ), found ) )
				link_add_file ( s, found );

		}

		link_pull ( s );

	}

	s.options.runtime = runtime;

}

void code::link_choose_start ( link_state& s ) {

	bool library = s.options.kind == link_kind::DLL;
	stock::text wanted ( s.options.system == os::system_kind::LINUX ? LINK_START_LINUX : library ? LINK_START_LIBRARY : s.options.subsystem == LINK_SUBSYSTEM_WINDOWS ? LINK_START_WINDOWS : LINK_START_CONSOLE );

	if ( link_is_arm_linux ( s ) && library ) {

		const coff_object* runtime = s.options.runtime;

		s.options.runtime = nullptr;
		link_pull ( s );
		s.options.runtime = runtime;

		if ( link_starts_globals ( s ) || s.named.has ( LINK_AT_EXIT ) ) {

			coff_object own = *s.options.start;

			s.options.entry = s.options.start_name;
			s.options.end = s.options.end_name;
			link_add_object ( s, stock::move ( own ), s.options.start->path );

		}

		link_open_system ( s );

		return;

	}

	if ( link_is_arm_linux ( s ) )
		link_open_system ( s );

	link_pull ( s );

	if ( s.options.system == os::system_kind::WINDOWS && s.options.default_libraries && link_needs_system_runtime ( s ) ) {

		s.default_libraries.push ( stock::text ( LINK_SYSTEM_RUNTIME ) );
		s.default_libraries.push ( stock::text ( LINK_SYSTEM_OLD_NAMES ) );
		link_open_defaults ( s );

	}

	bool found = s.named.has ( wanted );

	for ( const archive_file* one : s.archives )
		found = found || one->symbols.has ( wanted );

	if ( found ) {

		s.options.entry = wanted;

		return;

	}

	if ( library && !link_starts_globals ( s ) )
		return;

	bool through = s.options.system_start && link_shares ( s, stock::text ( LINK_SYSTEM_START ) );
	coff_object own = through ? *s.options.system_start : *s.options.start;

	s.options.entry = s.options.start_name;
	s.options.end = s.options.end_name;
	link_add_object ( s, stock::move ( own ), s.options.start->path );

}

bool code::link_needs_runtime ( const link_state& s ) {

	if ( !s.options.runtime )
		return false;

	for ( const coff_symbol& one : s.options.runtime->symbols ) {

		const int32_t* known = coff_is_global ( one ) && one.section > 0 ? s.named.find ( one.name ) : nullptr;

		if ( known && !link_defined ( s.globals [ *known ] ) && s.globals [ *known ].user >= 0 && !link_shares ( s, one.name ) )
			return true;

	}

	return false;

}

bool code::link_supplies ( const coff_object& object, const stock::text& name ) {

	for ( const coff_symbol& one : object.symbols )
		if ( coff_is_global ( one ) && one.section > 0 && one.name == name )
			return true;

	return false;

}

bool code::link_missing ( const link_state& s, const link_global& one ) {

	if ( link_defined ( one ) || one.common > 0 || ( one.user < 0 && !one.wanted ) || one.name == LINK_COOKIE_SYMBOL || one.name == LINK_CONFIG_SYMBOL )
		return false;

	if ( one.weak_input < 0 )
		return true;

	int32_t fallback = s.inputs [ one.weak_input ]->globals [ one.weak_symbol ];

	return fallback >= 0 && !link_defined ( s.globals [ fallback ] ) && s.globals [ fallback ].common == 0;

}

bool code::link_needs_system_runtime ( const link_state& s ) {

	for ( const link_global& one : s.globals ) {

		if ( !link_missing ( s, one ) || one.name == LINK_IMAGE_BASE_SYMBOL || s.alternate_from.has ( one.name ) || link_supplies ( *s.options.start, one.name ) )
			continue;

		bool known = false;

		for ( const link_known_import& entry : s.options.known )
			known = known || entry.name == one.name;

		known = known || link_shares ( s, one.name );

		if ( !known )
			return true;

	}

	return false;

}

bool code::link_pull ( link_state& s ) {

	bool changed = true;

	while ( changed ) {

		changed = link_open_defaults ( s );

		for ( const stock::text& name : s.includes )
			s.globals [ link_global_of ( s, name ) ].wanted = true;

		for ( int32_t a = 0; a < s.alternate_from.count ( ); a++ ) {

			const int32_t* from = s.named.find ( s.alternate_from [ a ] );

			if ( from && !link_defined ( s.globals [ *from ] ) && s.globals [ *from ].user >= 0 )
				s.globals [ link_global_of ( s, s.alternate_to [ a ] ) ].wanted = true;

		}

		for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

			link_global& one = s.globals [ g ];

			if ( link_defined ( one ) || one.common > 0 || ( one.user < 0 && !one.wanted ) )
				continue;

			if ( one.weak_input >= 0 ) {

				int32_t fallback = s.inputs [ one.weak_input ]->globals [ one.weak_symbol ];

				if ( fallback >= 0 && !s.globals [ fallback ].wanted ) {

					s.globals [ fallback ].wanted = true;
					changed = true;

				}

			}

			stock::text name = one.name;

			for ( int32_t a = 0; a < s.archives.count ( ); a++ ) {

				const int32_t* member = s.archives [ a ]->symbols.find ( name );

				if ( !member || s.archives [ a ]->members [ *member ].loaded )
					continue;

				link_load_member ( s, a, *member );
				changed = true;

				break;

			}

		}

		if ( !changed && link_needs_runtime ( s ) ) {

			coff_object own = *s.options.runtime;

			link_add_object ( s, stock::move ( own ), s.options.runtime->path );
			s.options.runtime = nullptr;
			changed = true;

		}

	}

	return s.errors == 0;

}

void code::link_finish_symbols ( link_state& s ) {

	const char* zeros [ 17 ] = { "__guard_fids_table", "__guard_fids_count", "__guard_flags", "__guard_iat_table", "__guard_iat_count", "__guard_longjmp_table", "__guard_longjmp_count", "__guard_eh_cont_table", "__guard_eh_cont_count", "__dynamic_value_reloc_table", "__enclave_config", "__volatile_metadata", "__hybrid_code_map", "__hybrid_code_map_count", "__hybrid_auxiliary_iat", "__hybrid_auxiliary_iat_copy", "__chpe_metadata" };

	for ( int32_t a = 0; a < s.alternate_from.count ( ); a++ ) {

		const int32_t* from = s.named.find ( s.alternate_from [ a ] );
		const int32_t* to = s.named.find ( s.alternate_to [ a ] );

		if ( !from || !to || link_defined ( s.globals [ *from ] ) || !link_defined ( s.globals [ *to ] ) )
			continue;

		link_global& alias = s.globals [ *from ];
		const link_global& target = s.globals [ *to ];

		alias.input = target.input;
		alias.symbol = target.symbol;
		alias.import = target.import;
		alias.thunk = target.thunk;
		alias.piece = target.piece;
		alias.offset = target.offset;
		alias.absolute = target.absolute;
		alias.image_base = target.image_base;
		alias.value = target.value;

	}

	for ( int32_t g = 0; g < s.globals.count ( ) && !s.shared.empty ( ); g++ )
		if ( link_missing ( s, s.globals [ g ] ) || ( s.globals [ g ].weak_input >= 0 && !link_defined ( s.globals [ g ] ) ) )
			link_take_shared ( s, g );

	if ( !s.shared.empty ( ) && s.options.kind != link_kind::DLL )
		link_export_asked ( s );

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		link_global& one = s.globals [ g ];

		if ( link_defined ( one ) || one.common > 0 )
			continue;

		bool imported = one.name.starts ( "__imp_" );
		stock::text plain = imported ? one.name.part ( 6, one.name.size ( ) - 6 ) : one.name;

		for ( const link_known_import& known : s.options.known ) {

			if ( known.name != plain )
				continue;

			import_entry entry;

			entry.symbol = plain;
			entry.name = plain;
			entry.dll = known.dll;
			entry.kind = ARCHIVES_IMPORT_CODE;
			link_add_import ( s, entry );

			break;

		}

	}

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		link_global& one = s.globals [ g ];

		if ( link_defined ( one ) )
			continue;

		if ( one.name == LINK_IMAGE_BASE_SYMBOL ) {

			one.image_base = true;

			continue;

		}

		for ( const char* zero : zeros )
			if ( one.name == zero )
				one.absolute = true;

	}

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		const link_global& one = s.globals [ g ];

		if ( !link_missing ( s, one ) )
			continue;

		stock::writer said;

		said.add ( "undefined symbol " ).add ( one.name );

		if ( one.user >= 0 )
			said.add ( ", used by " ).add ( s.inputs [ one.user ]->from );

		link_problem ( s, said );

	}

}

bool code::link_run ( link_state& s, stock::list < uint8_t >& out ) {

	bool linux = s.options.system == os::system_kind::LINUX;

	s.base = linux ? 0 : s.options.base != 0 ? s.options.base : s.options.kind == link_kind::DLL ? LINK_BASE_DLL : LINK_BASE_EXECUTABLE;

	for ( const stock::text& spec : s.options.exports )
		link_export_spec ( s, spec );

	if ( s.options.start && s.options.entry.empty ( ) )
		link_choose_start ( s );

	if ( !s.options.entry.empty ( ) )
		s.globals [ link_global_of ( s, s.options.entry ) ].wanted = true;

	if ( !s.options.end.empty ( ) )
		s.globals [ link_global_of ( s, s.options.end ) ].wanted = true;

	for ( link_export& one : s.exports )
		s.globals [ link_global_of ( s, one.target ) ].wanted = true;

	link_pull ( s );
	link_finish_symbols ( s );

	if ( s.errors > 0 || !layout_run ( s ) )
		return false;

	if ( s.options.kind == link_kind::DLL && s.outputs [ LINK_OUT_TLS ].virtual_size != 0 ) {

		stock::writer said;

		said.add ( "thread_local variables are not supported in a library yet: the system does not start them with their values in one loaded at run time; keep them in the program" );
		link_problem ( s, said );

		return false;

	}

	if ( s.options.notes )
		database_write ( s, *s.options.notes );

	if ( linux )
		elf_image_write ( s, out );
	else
		image_write ( s, out );

	if ( s.options.map )
		map_write ( s, *s.options.map );

	return s.errors == 0;

}