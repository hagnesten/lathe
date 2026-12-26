#include "content/guests/casting/casting.h"
#include "content/guests/molding/molding.h"
#include "content/guests/unsealing/unsealing.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/hex/hex.h"
#include "stock/codecs/xxhash/xxhash.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

content::guest_company::~guest_company ( ) {

	for ( guest_cast* one : casts )
		stock::destroy ( one );

	for ( sheet* one : sheets )
		stock::destroy ( one );

}

uint64_t content::hash_of ( const guest_link& link ) {

	return stock::hash_of ( hash_of ( link.id ) ^ static_cast < uint64_t > ( link.file ) );

}

const content::guest_cast& content::casting_of ( guest_company& company, int32_t file, int32_t depth ) {

	const int32_t* found = company.cast_at.find ( file );

	if ( found )
		return *company.casts [ *found ];

	guest_cast& made = *stock::create < guest_cast > ( stock::memory_tag::ASSETS );
	const guest_file& from = company.census.files [ file ];
	sheet* read = nullptr;

	company.cast_at.set ( file, company.casts.count ( ) );
	company.casts.push ( &made );
	made.busy = true;

	if ( from.asset == asset_kind::MODEL ) {

		casting_model ( company, file, made );

	} else if ( casting_sheet ( company, from, read, made.wrong ) ) {

		casting_fill ( company, *read, made, depth );
		made.ready = made.wrong.empty ( );

	}

	made.busy = false;

	return made;

}

bool content::casting_sheet ( guest_company& company, const guest_file& file, sheet*& out, stock::text& why ) {

	const int32_t* found = company.sheet_at.find ( file.relative );
	stock::list < uint8_t > held;

	if ( found ) {

		out = company.sheets [ *found ];
		return true;

	}

	if ( os::file_load ( file.path, held ) != os::file_error::NONE ) {

		why = stock::text ( "it cannot be read" );
		return false;

	}

	bool sealed = unsealing_is ( held.data ( ), held.count ( ) );

	if ( !sealed && ( held.count ( ) < 5 || !stock::bytes_equal ( held.data ( ), "%YAML", 5 ) ) ) {

		why = stock::text ( "it is neither text nor a file as Unity's editor saves them" );
		return false;

	}

	out = stock::create < sheet > ( stock::memory_tag::ASSETS );
	company.sheets.push ( out );

	if ( sealed ? !unsealing_read ( held.data ( ), held.count ( ), *out, why ) : !sheets_read ( reinterpret_cast < const char* > ( held.data ( ) ), held.count ( ), *out, why ) )
		return false;

	company.sheet_at.set ( file.relative, company.sheets.count ( ) - 1 );

	return true;

}

void content::casting_fill ( guest_company& company, const sheet& from, guest_cast& out, int32_t depth ) {

	for ( const sheet_page& page : from.pages ) {

		int32_t body = from.nodes [ page.root ].first;
		guest_link source = casting_link ( from, sheets_child ( from, body, "m_CorrespondingSourceObject" ) );

		if ( body < 0 )
			continue;

		if ( page.stripped ) {

			guest_link instance = casting_link ( from, sheets_child ( from, body, "m_PrefabInstance" ) );

			if ( source.file != 0 && instance.file != 0 && page.id != casting_masked ( source.file, instance.file ) )
				out.same.set ( page.id, casting_masked ( source.file, instance.file ) );

			continue;

		}

		if ( page.type == CASTING_INSTANCE )
			continue;

		guest_part& made = out.parts.emplace ( );

		made.id = page.id;
		made.type = page.type;
		made.from = &from;
		made.node = body;
		made.owner = casting_link ( from, sheets_child ( from, body, "m_GameObject" ) ).file;
		made.father = casting_link ( from, sheets_child ( from, body, "m_Father" ) ).file;

		if ( !out.known.has ( page.id ) )
			out.known.set ( page.id, out.parts.count ( ) - 1 );

	}

	for ( const sheet_page& page : from.pages )
		if ( page.type == CASTING_INSTANCE && !page.stripped && out.wrong.empty ( ) )
			casting_instance ( company, from, page, out, depth );

	for ( guest_part& one : out.parts ) {

		one.owner = casting_same ( out, one.owner );
		one.father = casting_same ( out, one.father );

	}

	casting_drop_under ( out );

	for ( const guest_part& one : out.parts )
		if ( out.root == 0 && !one.gone && one.father == 0 && ( one.type == CASTING_PLACE || one.type == CASTING_RECTANGLE ) )
			out.root = one.id;

}

void content::casting_model ( guest_company& company, int32_t file, guest_cast& out ) {

	const guest_model& look = casting_model_look ( company, file );
	guest_part object;
	guest_part place;

	object.id = 1;
	object.type = CASTING_OBJECT;
	object.model = file;
	place.id = 2;
	place.type = CASTING_PLACE;
	place.model = file;
	place.owner = 1;
	out.parts.push ( object );
	out.parts.push ( place );
	out.known.set ( 1, 0 );
	out.known.set ( 2, 1 );
	out.root = 2;
	out.ready = look.fine;

	if ( !look.fine )
		out.wrong = stock::text ( "Lathe cannot read the model" );

}

const content::guest_model& content::casting_model_look ( guest_company& company, int32_t file ) {

	const guest_model* found = company.models.find ( file );

	if ( found )
		return *found;

	models::model held;
	guest_model made;
	stock::text why;
	int32_t roots = 0;

	if ( company.census.files [ file ].asset != asset_kind::MODEL ) {

		molding_look ( company, file, made );
		company.models.set ( file, made );

		return *company.models.find ( file );

	}

	made.file = company.census.files [ file ].relative;
	made.fine = models::model_load ( company.census.files [ file ].path, held, why );

	for ( const models::model_node& node : held.nodes ) {

		if ( node.parent >= 0 )
			continue;

		roots++;
		made.root = node.rest;

	}

	made.single = roots == 1;

	for ( const models::model_part& part : held.parts )
		if ( made.looks.find ( part.material ) < 0 )
			made.looks.push ( part.material );

	casting_model_shapes ( held, made );
	casting_model_marks ( company.census, company.census.files [ file ], made );
	company.models.set ( file, made );

	return *company.models.find ( file );

}

bool content::casting_marks ( const stock::text& path, sheet& out ) {

	const char* head = "--- !u!0 &1\n";
	stock::list < uint8_t > bytes;
	stock::list < char > letters;
	stock::text why;

	if ( os::file_load ( stock::writer ( ).add ( path ).add ( CENSUS_MARK ).take ( ), bytes ) != os::file_error::NONE || bytes.count ( ) > CENSUS_MARK_MOST )
		return false;

	letters.add ( head, stock::length ( head ) );
	letters.add ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return sheets_read ( letters.data ( ), letters.count ( ), out, why ) && !out.pages.empty ( );

}

void content::casting_model_shapes ( const models::model& from, guest_model& out ) {

	stock::table < stock::text, int32_t > before;

	for ( int32_t i = 0; i < from.nodes.count ( ); i++ ) {

		guest_shape made;

		for ( const models::model_part& part : from.parts )
			if ( part.node == i && made.looks.find ( part.material ) < 0 )
				made.looks.push ( part.material );

		if ( made.looks.empty ( ) )
			continue;

		const int32_t* seen = before.find ( from.nodes [ i ].name );
		int32_t count = seen ? *seen : 0;

		made.name = from.nodes [ i ].name;
		made.place = models::model_split ( from.nodes [ i ].rest_world );
		made.ids.push ( casting_hash ( "Mesh", made.name, count ) );
		casting_shape_drawn ( from, i, made );
		before.set ( made.name, count + 1 );
		out.shapes.push ( stock::move ( made ) );

	}

	if ( out.shapes.empty ( ) && !from.parts.empty ( ) )
		out.shapes.emplace ( ).looks = out.looks;

}

int64_t content::casting_hash ( const char* kind, const stock::text& name, int32_t before ) {

	stock::text words = stock::writer ( ).add ( "Type:" ).add ( kind ).add ( "->" ).add ( name ).number ( before ).take ( );

	return static_cast < int64_t > ( stock::xxhash_64 ( reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ) ) );

}

void content::casting_shape_drawn ( const models::model& from, int32_t node, guest_shape& out ) {

	const char* kinds [ 2 ] = { "MeshRenderer", "SkinnedMeshRenderer" };
	stock::text path = from.nodes [ node ].name;

	for ( int32_t up = from.nodes [ node ].parent, i = 0; up >= 0 && i < CASTING_DEEPEST; up = from.nodes [ up ].parent, i++ )
		path = stock::writer ( ).add ( from.nodes [ up ].name ).letter ( '/' ).add ( path ).take ( );

	const stock::text places [ 3 ] = { stock::writer ( ).add ( CASTING_TOP ).letter ( '/' ).add ( path ).take ( ), stock::writer ( ).add ( CASTING_TOP ).add ( "/root/" ).add ( path ).take ( ), stock::writer ( ).add ( CASTING_TOP ).add ( "/root" ).take ( ) };

	for ( const char* kind : kinds )
		for ( const stock::text& place : places )
			out.drawn.push ( casting_hash ( kind, stock::writer ( ).add ( place ).letter ( '/' ).add ( kind ).take ( ), 0 ) );

}

void content::casting_model_marks ( const guest_census& census, const guest_file& file, guest_model& out ) {

	sheet held;

	if ( !casting_marks ( file.path, held ) )
		return;

	for ( int32_t top = held.nodes [ held.pages [ 0 ].root ].first; top >= 0; top = held.nodes [ top ].next ) {

		int32_t named = sheets_child ( held, top, "internalIDToNameTable" );
		int32_t older = sheets_child ( held, top, "fileIDToRecycleName" );

		for ( int32_t at = named < 0 ? SHEETS_NONE : held.nodes [ named ].first; at >= 0; at = held.nodes [ at ].next )
			casting_shape_named ( sheets_text ( held, sheets_child ( held, at, "second" ) ), sheets_whole ( held, sheets_under ( held, at, "first", "43" ), 0 ), out );

		for ( int32_t at = older < 0 ? SHEETS_NONE : held.nodes [ older ].first; at >= 0; at = held.nodes [ at ].next ) {

			stock::text key = sheets_key ( held, at );
			int64_t id = 0;

			if ( stock::scan_number ( key.get ( ), key.size ( ), id ).fine )
				casting_shape_named ( sheets_text ( held, at ), id, out );

		}

		casting_model_coats ( held, top, out );

		if ( sheets_whole ( held, sheets_under ( held, top, "materials", "materialLocation" ), 1 ) == 0 )
			casting_model_search ( census, file, out );

	}

}

void content::casting_shape_named ( const stock::text& name, int64_t id, guest_model& out ) {

	int64_t kind = id / CASTING_KIND_STEP;
	bool drawn = kind == CASTING_DRAWN || kind == CASTING_SKINNED;

	if ( id == 0 || ( id > 0 && id < CASTING_KIND_STEP * CASTING_KINDS && !drawn && kind != CASTING_MESH ) )
		return;

	for ( guest_shape& one : out.shapes ) {

		if ( !( one.name == name ) && !( drawn && name == CASTING_TOP && out.shapes.count ( ) == 1 ) )
			continue;

		( drawn ? one.drawn : one.ids ).push ( id );

		return;

	}

}

void content::casting_model_coats ( const sheet& held, int32_t top, guest_model& out ) {

	int32_t list = sheets_child ( held, top, "externalObjects" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : held.nodes [ list ].first; at >= 0; at = held.nodes [ at ].next )
		if ( sheets_text ( held, sheets_under ( held, at, "first", "type" ) ).ends ( "Material" ) )
			casting_dress ( out.coats, sheets_text ( held, sheets_under ( held, at, "first", "name" ) ), casting_link ( held, sheets_child ( held, at, "second" ) ) );

}

void content::casting_model_search ( const guest_census& census, const guest_file& file, guest_model& out ) {

	stock::text folder = stock::path_parent ( file.relative );
	stock::text stem = stock::path_stem ( file.relative );

	for ( const stock::text& look : out.looks ) {

		const guest_file* best = nullptr;
		bool known = look.empty ( );

		for ( const guest_dress& one : out.coats )
			known = known || one.name == look;

		for ( int32_t i = 0; i < census.files.count ( ) && !known; i++ ) {

			const guest_file& one = census.files [ i ];

			if ( one.kind != guest_kind::MATERIAL )
				continue;

			stock::text name = stock::path_stem ( one.relative );
			bool fits = name == look || name == stock::writer ( ).add ( stem ).letter ( '-' ).add ( look ).take ( );

			if ( fits && ( !best || ( one.relative.starts ( folder.get ( ) ) && !best->relative.starts ( folder.get ( ) ) ) ) )
				best = &one;

		}

		if ( best )
			casting_dress ( out.coats, look, guest_link { CASTING_COAT_FILE, best->id } );

	}

}

int32_t content::casting_shape ( const guest_model& in, int64_t id ) {

	for ( int32_t i = 0; i < in.shapes.count ( ); i++ )
		if ( in.shapes.count ( ) == 1 || in.shapes [ i ].ids.find ( id ) >= 0 )
			return i;

	return CENSUS_NONE;

}

int32_t content::casting_shape_of ( const guest_model& in, int64_t drawn ) {

	for ( int32_t i = 0; i < in.shapes.count ( ); i++ )
		if ( in.shapes.count ( ) == 1 || in.shapes [ i ].drawn.find ( drawn ) >= 0 )
			return i;

	return CENSUS_NONE;

}

void content::casting_dress ( stock::list < guest_dress >& to, const stock::text& name, const guest_link& link ) {

	for ( guest_dress& one : to ) {

		if ( !( one.name == name ) )
			continue;

		one.link = link;

		return;

	}

	to.push ( guest_dress { name, link } );

}

void content::casting_instance ( guest_company& company, const sheet& from, const sheet_page& page, guest_cast& out, int32_t depth ) {

	int32_t body = from.nodes [ page.root ].first;
	int32_t changes = sheets_child ( from, body, "m_Modification" );
	guest_link source = casting_link ( from, sheets_child ( from, body, "m_SourcePrefab" ) );
	guest_link parent = casting_link ( from, sheets_child ( from, changes, "m_TransformParent" ) );
	const int32_t* found = company.census.known.find ( source.id );

	if ( !found || depth >= CASTING_DEEPEST ) {

		guest_part& lost = out.parts.emplace ( );

		lost.id = page.id;
		lost.type = CASTING_INSTANCE;
		lost.from = &from;
		lost.node = body;
		return;

	}

	const guest_cast& inner = casting_of ( company, *found, depth + 1 );

	if ( inner.busy || inner.parts.count ( ) + out.parts.count ( ) > CASTING_PARTS_MOST ) {

		out.wrong = inner.busy ? stock::writer ( ).add ( company.census.files [ *found ].relative ).add ( " holds itself" ).take ( ) : stock::text ( "it has more parts than Lathe takes" );
		return;

	}

	for ( const guest_part& one : inner.parts ) {

		guest_part& made = out.parts.push ( one );

		made.id = casting_masked ( one.id, page.id );
		made.mask = one.mask ^ page.id;
		made.owner = one.owner == 0 ? 0 : casting_masked ( one.owner, page.id );
		made.father = one.father == 0 ? 0 : casting_masked ( one.father, page.id );

		if ( one.id == inner.root )
			made.father = parent.file;

		out.known.set ( made.id, out.parts.count ( ) - 1 );

	}

	for ( int32_t i = 0; i < inner.same.count ( ); i++ )
		out.same.set ( casting_masked ( inner.same.keys [ i ], page.id ), casting_masked ( inner.same.values [ i ], page.id ) );

	bool model = company.census.files [ *found ].asset == asset_kind::MODEL;

	if ( model ) {

		for ( const sheet_page& other : from.pages ) {

			int32_t inside = from.nodes [ other.root ].first;

			if ( !other.stripped || casting_link ( from, sheets_child ( from, inside, "m_PrefabInstance" ) ).file != page.id )
				continue;

			out.same.set ( other.id, casting_masked ( other.type == CASTING_OBJECT ? 1 : 2, page.id ) );

		}

	}

	casting_changes ( from, sheets_child ( from, changes, "m_Modifications" ), page.id, model, out );
	casting_drop ( from, sheets_child ( from, changes, "m_RemovedComponents" ), page.id, out );
	casting_drop ( from, sheets_child ( from, changes, "m_RemovedGameObjects" ), page.id, out );

}

void content::casting_changes ( const sheet& from, int32_t list, int64_t instance, bool model, guest_cast& out ) {

	int64_t root = 0;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; model && root == 0 && at >= 0; at = from.nodes [ at ].next )
		if ( sheets_text ( from, sheets_child ( from, at, "propertyPath" ) ).starts ( "m_LocalPosition" ) )
			root = casting_link ( from, sheets_child ( from, at, "target" ) ).file;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		int64_t target = casting_link ( from, sheets_child ( from, at, "target" ) ).file;
		guest_change made;

		made.path = sheets_text ( from, sheets_child ( from, at, "propertyPath" ) );
		made.value = sheets_text ( from, sheets_child ( from, at, "value" ) );
		made.link = casting_link ( from, sheets_child ( from, at, "objectReference" ) );
		made.target = target;

		if ( model ) {

			bool object = made.path == "m_Name" || made.path == "m_IsActive" || made.path == CASTING_MACHINE;

			if ( object || target == root )
				out.same.set ( casting_masked ( target, instance ), casting_masked ( object ? 1 : 2, instance ) );

		}

		int64_t to = model && made.path.starts ( CASTING_COATS ) ? casting_masked ( 1, instance ) : casting_same ( out, casting_masked ( target, instance ) );
		guest_part* part = target == 0 ? nullptr : casting_part ( out, to );

		if ( part )
			part->changes.push ( stock::move ( made ) );

	}

}

void content::casting_drop ( const sheet& from, int32_t list, int64_t instance, guest_cast& out ) {

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		guest_part* part = casting_part ( out, casting_same ( out, casting_masked ( casting_link ( from, at ).file, instance ) ) );

		if ( part )
			part->gone = true;

	}

}

void content::casting_drop_under ( guest_cast& out ) {

	for ( bool more = true; more; ) {

		more = false;

		for ( guest_part& one : out.parts ) {

			const guest_part* owner = one.owner == 0 ? nullptr : casting_part ( out, one.owner );
			const guest_part* father = one.father == 0 ? nullptr : casting_part ( out, one.father );
			bool place = one.type == CASTING_PLACE || one.type == CASTING_RECTANGLE;

			if ( one.gone || !( ( owner && owner->gone ) || ( father && father->gone ) ) )
				continue;

			one.gone = true;
			more = true;

			guest_part* object = place ? casting_part ( out, one.owner ) : nullptr;

			if ( object )
				object->gone = true;

		}

	}

}

content::guest_link content::casting_link ( const sheet& from, int32_t node ) {

	guest_link made;
	int32_t id = sheets_child ( from, node, "guid" );

	made.file = sheets_whole ( from, sheets_child ( from, node, "fileID" ), 0 );

	if ( id >= 0 )
		census_id ( from.letters.data ( ) + from.nodes [ id ].text, from.nodes [ id ].text_size, made.id );

	return made;

}

int64_t content::casting_masked ( int64_t id, int64_t mask ) {

	return mask == 0 ? id : ( id ^ mask ) & CASTING_MASK;

}

int64_t content::casting_same ( const guest_cast& in, int64_t id ) {

	for ( int32_t i = 0; i < CASTING_DEEPEST; i++ ) {

		const int64_t* found = in.same.find ( id );

		if ( !found )
			break;

		id = *found;

	}

	return id;

}

content::guest_part* content::casting_part ( guest_cast& in, int64_t id ) {

	const int32_t* found = in.known.find ( id );

	return found ? &in.parts [ *found ] : nullptr;

}

const content::guest_part* content::casting_part ( const guest_cast& in, int64_t id ) {

	const int32_t* found = in.known.find ( id );

	return found ? &in.parts [ *found ] : nullptr;

}

const content::guest_change* content::casting_change ( const guest_part& part, const char* first, const char* second ) {

	int32_t head = stock::length ( first );

	for ( int32_t i = part.changes.count ( ) - 1; i >= 0; i-- ) {

		const guest_change& one = part.changes [ i ];

		if ( second ? one.path.size ( ) == head + 1 + stock::length ( second ) && one.path.starts ( first ) && one.path [ head ] == '.' && one.path.ends ( second ) : one.path == first )
			return &one;

	}

	return nullptr;

}

double content::casting_real ( const guest_part& part, const char* first, const char* second, double otherwise ) {

	const guest_change* change = casting_change ( part, first, second );
	double value = 0.0;

	if ( change && stock::scan_real ( change->value.get ( ), change->value.size ( ), value ).fine )
		return value;

	if ( !part.from )
		return otherwise;

	int32_t node = sheets_child ( *part.from, part.node, first );

	return sheets_real ( *part.from, second ? sheets_child ( *part.from, node, second ) : node, otherwise );

}

int64_t content::casting_whole ( const guest_part& part, const char* first, const char* second, int64_t otherwise ) {

	const guest_change* change = casting_change ( part, first, second );
	int64_t value = 0;

	if ( change && stock::scan_number ( change->value.get ( ), change->value.size ( ), value ).fine )
		return value;

	if ( !part.from )
		return otherwise;

	int32_t node = sheets_child ( *part.from, part.node, first );

	return sheets_whole ( *part.from, second ? sheets_child ( *part.from, node, second ) : node, otherwise );

}

stock::text content::casting_text ( const guest_part& part, const char* first ) {

	const guest_change* change = casting_change ( part, first, nullptr );

	if ( change || !part.from )
		return change ? change->value : stock::text ( );

	return sheets_text ( *part.from, sheets_child ( *part.from, part.node, first ) );

}

content::guest_link content::casting_points ( const guest_cast& in, const guest_part& part, const char* first ) {

	const guest_change* change = casting_change ( part, first, nullptr );

	if ( change || !part.from )
		return change ? change->link : guest_link ( );

	guest_link made = casting_link ( *part.from, sheets_child ( *part.from, part.node, first ) );

	if ( made.file != 0 && made.id == guest_id ( ) )
		made.file = casting_same ( in, casting_masked ( made.file, part.mask ) );

	return made;

}

bool content::casting_bytes ( const sheet& held, int32_t node, stock::list < uint8_t >& out ) {

	out.clear ( );

	return node >= 0 && held.nodes [ node ].kind == sheet_kind::TEXT && held.nodes [ node ].text_size > 0 && stock::hex_read ( held.letters.data ( ) + held.nodes [ node ].text, held.nodes [ node ].text_size, out );

}