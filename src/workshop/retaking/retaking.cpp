#include "workshop/retaking/retaking.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/cooking/cache/cache.h"
#include "models/model/model.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/tiling/tiling.h"
#include "stock/codecs/hex/hex.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/adopting/adopting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/layers/layers.h"
#include "workshop/levels/levels.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"

void workshop::retaking_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "entity_import_again",
		.title = "Import again",
		.description = "Takes what changed in the tile map or layered art an entity was made from into the entities it made, and keeps what was changed here: places, names, colors, components, painted tiles, added and deleted entities. It is one step.",
		.menu = "Entity/2D tools/Import again",
		.keywords = "reimport update refresh tiled ldtk map photoshop psd layers changed merge",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
		.run = retaking_again,
		.arguments = {
			{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity the map or art made, or any under it, as @id; the selected one when left out" },
			{ .name = "clash", .kind = argument_kind::CHOICE, .tip = "Which value stays where both sides changed the same one: keep the scene's, or take the file's", .fallback = "keep", .choices = "keep take" }
		}
	} );

}

bool workshop::retaking_map ( action_context& at, const action_values& given, action_result& out ) {

	return retaking_make ( at, given, "entity_create_map", levels_create, out );

}

bool workshop::retaking_layers ( action_context& at, const action_values& given, action_result& out ) {

	return retaking_make ( at, given, "entity_create_layers", layers_create, out );

}

bool workshop::retaking_make ( action_context& at, const action_values& given, const char* action, retaking_maker make, action_result& out ) {

	if ( !make ( at, given, out ) )
		return false;

	uint64_t top = actions_id ( out.value.get ( ) );
	const char* pixels = given.get ( "pixels" );
	retaking_source from;
	stock::text why;

	if ( !top )
		return true;

	from.action = stock::text ( action );
	from.path = stock::text ( given.get ( "path" ) );
	from.pixels = stock::text ( pixels && pixels [ 0 ] ? pixels : "-" );
	retaking_write ( retaking_file ( top ), stock::writer ( ).add ( retaking_head ( from ) ).add ( retaking_letters ( *at.doc, top ) ).take ( ), why );

	return true;

}

stock::text workshop::retaking_file ( uint64_t top ) {

	return stock::writer ( ).add ( RETAKING_FOLDER "/" ).natural ( top ).add ( ".scene" ).take ( );

}

bool workshop::retaking_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );

	content::cache_ignore ( stock::path_parent ( stock::path_parent ( full ) ) );

	if ( os::folder_ready ( stock::path_parent ( full ) ) && os::file_replace ( full, text.get ( ), text.size ( ), false ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( full ).take ( );

	return false;

}

stock::text workshop::retaking_letters ( const document& doc, uint64_t top ) {

	stock::list < uint64_t > left;
	stock::writer out;
	int32_t count = 0;

	out.add ( JOINING_SCENE ).number ( SCENE_VERSION ).letter ( '\n' );
	left.push ( top );

	while ( !left.empty ( ) && count++ < RETAKING_ENTITIES_MOST ) {

		world::entity one = journal_entity ( doc, left.back ( ) );
		const world::entity* children = nullptr;

		out.add ( journal_words ( doc, left.back ( ), stock::text ( ) ) );
		left.pop ( );

		int32_t under = one.valid ( ) ? world::hierarchy_children ( *doc.in, one, children ) : 0;

		for ( int32_t i = 0; i < under; i++ )
			left.push ( world::scene_key ( *doc.in, children [ i ] ) );

	}

	return out.take ( );

}

stock::text workshop::retaking_head ( const retaking_source& from ) {

	return stock::writer ( ).add ( "from " ).add ( from.action ).letter ( ' ' ).add ( from.pixels ).letter ( ' ' ).add ( from.path ).letter ( '\n' ).take ( );

}

bool workshop::retaking_read ( const stock::text& root, uint64_t top, retaking_source& from, stock::text& whole, stock::text& letters ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::path_join ( root, retaking_file ( top ) ), bytes ) != os::file_error::NONE )
		return false;

	whole = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	int32_t end = whole.find ( "\n" );
	stock::text head = whole.part ( 0, stock::max ( end, 0 ) );
	int32_t first = head.find ( " " );
	stock::text rest = first > 0 ? head.part ( first + 1, head.size ( ) - first - 1 ) : stock::text ( );
	int32_t second = rest.find ( " " );
	stock::text last = second > 0 ? rest.part ( second + 1, rest.size ( ) - second - 1 ) : stock::text ( );
	int32_t third = last.find ( " " );

	if ( !head.starts ( "from " ) || second <= 0 || third <= 0 )
		return false;

	from.action = rest.part ( 0, second );
	from.pixels = last.part ( 0, third );
	from.path = last.part ( third + 1, last.size ( ) - third - 1 );
	letters = whole.part ( end + 1, whole.size ( ) - end - 1 );

	return true;

}

bool workshop::retaking_again ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const char* named = given.get ( "id" );
	uint64_t top = named && named [ 0 ] ? actions_id ( named ) : at.selection.empty ( ) ? 0 : at.selection [ 0 ];
	stock::text root = browsing_root ( *at.game );
	retaking_source from;
	stock::text whole;
	stock::text base;
	stock::text now;
	stock::text joined;
	uint64_t fresh = 0;
	bool take = stock::equal ( given.get ( "clash" ), "take" );
	bool known = false;

	for ( int32_t deep = 0; top && deep < MODEL_DEPTH_MOST; deep++ ) {

		world::entity one = journal_entity ( doc, top );

		if ( !one.valid ( ) )
			break;

		known = retaking_read ( root, top, from, whole, base );

		if ( known )
			break;

		world::entity above = world::hierarchy_parent ( *doc.in, one );

		top = above.valid ( ) ? world::scene_key ( *doc.in, above ) : 0;

	}

	if ( !known ) {

		out.message = stock::text ( "pick an entity made from a tile map or layered art on this PC; what it was made from is not known here" );

		return false;

	}

	if ( !retaking_fresh ( at, from, fresh, now, out.message ) )
		return false;

	stock::table < stock::text, stock::text > names;
	stock::text top_name = stock::writer ( ).letter ( '@' ).natural ( top ).take ( );
	stock::text fresh_name = stock::writer ( ).letter ( '@' ).natural ( fresh ).take ( );
	content::joint_text before;
	content::joint_text after;

	content::joining_split ( base, true, before );
	content::joining_split ( now, true, after );
	names.set ( fresh_name, top_name );
	retaking_pair ( before, after, top_name, fresh_name, 0, names );

	for ( const content::joint_entity& one : after.entities )
		if ( !names.has ( one.name ) )
			names.set ( one.name, stock::writer ( ).letter ( '@' ).natural ( world::scenes_new_id ( *doc.in, *doc.set ) ).take ( ) );

	now = retaking_renamed ( now, names );

	stock::text kept_now = stock::writer ( ).add ( retaking_head ( from ) ).add ( now ).take ( );
	stock::text mine = retaking_inside ( retaking_letters ( doc, top ), top_name, true );

	base = retaking_inside ( base, top_name, false );
	now = retaking_inside ( now, top_name, false );

	adopted_count count;
	int32_t kept = retaking_paint ( mine, take, base, now );

	kept += content::joining_texts ( base, mine, now, take, joined );

	if ( !adopting_merge ( doc, mine, joined, count, out.message ) )
		return false;

	if ( !( kept_now == whole ) && !journal_file ( doc, retaking_file ( top ).get ( ), whole, kept_now, retaking_write, "" ) ) {

		out.message = doc.problem;

		return false;

	}

	stock::writer said;

	said.add ( "took in " ).number ( count.changed ).add ( count.changed == 1 ? " change from " : " changes from " ).add ( from.path );

	if ( kept > 0 )
		said.add ( "; " ).number ( kept ).add ( kept == 1 ? " value changed on both sides, kept as it is here" : " values changed on both sides, kept as they are here" );

	out.value = top_name;
	out.message = said.take ( );

	return true;

}

bool workshop::retaking_fresh ( action_context& at, const retaking_source& from, uint64_t& top, stock::text& letters, stock::text& why ) {

	world::world into;
	world::scene_set set;
	document spare;
	action_context there = at;
	action_values given;
	action_result made;

	world::world_start ( into );
	into.types = at.doc->in->types;
	world::scenes_start ( set, world::scenes_new_id ( *at.doc->in, *at.doc->set ) );

	uint32_t scene = world::scenes_open ( set, "again" );

	journal_open ( spare, "again", into, set, scene );
	there.doc = &spare;
	there.selection.clear ( );
	given.names.push ( stock::text ( "path" ) );
	given.values.push ( from.path );

	if ( !( from.pixels == "-" ) ) {

		given.names.push ( stock::text ( "pixels" ) );
		given.values.push ( from.pixels );

	}

	journal_begin ( spare, "Again", "" );

	bool fine = from.action == "entity_create_map" ? levels_create ( there, given, made ) : from.action == "entity_create_layers" && layers_create ( there, given, made );

	journal_end ( spare );

	if ( !fine ) {

		why = made.message.empty ( ) ? stock::writer ( ).add ( "what made the entity is not known: " ).add ( from.action ).take ( ) : made.message;

		return false;

	}

	top = actions_id ( made.value.get ( ) );
	letters = retaking_letters ( spare, top );

	return true;

}

void workshop::retaking_twigs ( const content::joint_text& in, const stock::text& parent, stock::list < retaking_twig >& out ) {

	for ( int32_t i = 0; i < in.entities.count ( ); i++ ) {

		const content::joint_entity& one = in.entities [ i ];

		if ( !( one.parent == parent ) )
			continue;

		retaking_twig made;
		stock::text order = retaking_value ( &one, "parent", "parent.order" );
		stock::writer print;

		made.at = i;
		made.name = retaking_value ( &one, "name", "name.value" );
		made.place = retaking_value ( &one, "position", "position.value" );
		made.words = retaking_value ( &one, "object_2d", "object_2d.properties" );
		stock::scan_number ( order.get ( ), order.size ( ), made.order );

		for ( const content::joint_part& part : one.parts ) {

			if ( part.name == "parent" || part.name == "entity" )
				continue;

			for ( const content::joint_field& field : part.fields )
				if ( field.line.find ( " @" ) < 0 )
					print.add ( field.line.part ( one.name.size ( ), field.line.size ( ) - one.name.size ( ) ) ).letter ( '\n' );

		}

		made.print = print.take ( );
		out.push ( stock::move ( made ) );

	}

	stock::sort_stable ( out, [ ] ( const retaking_twig& a, const retaking_twig& b ) { return a.order < b.order; } );

}

void workshop::retaking_pair ( const content::joint_text& base, const content::joint_text& now, const stock::text& base_parent, const stock::text& now_parent, int32_t depth, stock::table < stock::text, stock::text >& out ) {

	stock::list < retaking_twig > olds;
	stock::list < retaking_twig > news;

	if ( depth > MODEL_DEPTH_MOST )
		return;

	retaking_twigs ( base, base_parent, olds );
	retaking_twigs ( now, now_parent, news );

	for ( int32_t way = 0; way < RETAKING_WAYS; way++ ) {

		stock::table < stock::text, stock::list < int32_t > > waiting;

		auto key = [ & ] ( const retaking_twig& one ) {

			const stock::text& more = way == 0 ? one.print : way == 1 ? one.words : way == 2 ? one.place : one.name;

			return more.empty ( ) || ( way == 1 && more == "\"\"" ) ? stock::text ( ) : stock::writer ( ).add ( one.name ).letter ( '\n' ).add ( more ).take ( );

		};

		for ( int32_t i = olds.count ( ) - 1; i >= 0; i-- )
			if ( !olds [ i ].paired && !key ( olds [ i ] ).empty ( ) )
				waiting.at_or_add ( key ( olds [ i ] ) ).push ( i );

		for ( retaking_twig& one : news ) {

			stock::list < int32_t >* found = one.paired ? nullptr : waiting.find ( key ( one ) );

			if ( !found || found->empty ( ) )
				continue;

			retaking_twig& other = olds [ found->back ( ) ];

			found->pop ( );
			one.paired = other.paired = true;
			out.set ( now.entities [ one.at ].name, base.entities [ other.at ].name );
			retaking_pair ( base, now, base.entities [ other.at ].name, now.entities [ one.at ].name, depth + 1, out );

		}

	}

}

stock::text workshop::retaking_renamed ( const stock::text& letters, const stock::table < stock::text, stock::text >& names ) {

	stock::writer out;

	for ( int32_t at = 0; at < letters.size ( ); ) {

		int32_t end = at + 1;

		while ( letters [ at ] == '@' && end < letters.size ( ) && letters [ end ] >= '0' && letters [ end ] <= '9' )
			end++;

		if ( end == at + 1 ) {

			out.letter ( letters [ at++ ] );

			continue;

		}

		stock::text name = letters.part ( at, end - at );
		const stock::text* other = names.find ( name );

		out.add ( other ? *other : name );
		at = end;

	}

	return out.take ( );

}

stock::text workshop::retaking_inside ( const stock::text& letters, const stock::text& top, bool mine ) {

	content::joint_text read;
	stock::writer out;

	content::joining_split ( letters, true, read );
	out.add ( JOINING_SCENE ).number ( SCENE_VERSION ).letter ( '\n' );

	for ( const content::joint_entity& one : read.entities ) {

		for ( const content::joint_part& part : one.parts ) {

			if ( one.name == top && ( part.name == "parent" || ( !mine && ( part.name == "entity" || part.name == "position" ) ) ) )
				continue;

			for ( const content::joint_field& field : part.fields ) {

				int32_t link = field.line.find_last ( '@' );
				bool links = link > 0 && field.line [ link - 1 ] == ' ' && field.line.find ( "\"" ) < 0;

				if ( links && !read.places.has ( field.line.part ( link, field.line.size ( ) - link ) ) )
					continue;

				out.add ( field.line ).letter ( '\n' );

			}

		}

	}

	return out.take ( );

}

stock::text workshop::retaking_value ( const content::joint_entity* in, const char* part, const char* field ) {

	const content::joint_field* found = content::joining_field ( content::joining_part ( in, stock::text ( part ) ), stock::text ( field ) );
	int32_t from = found ? in->name.size ( ) + 1 + found->key.size ( ) + 1 : 0;

	return found && from < found->line.size ( ) ? found->line.part ( from, found->line.size ( ) - from ) : stock::text ( );

}

bool workshop::retaking_cells_read ( const content::joint_entity* in, retaking_cells& out ) {

	stock::text width = retaking_value ( in, "tile_map_2d", "tile_map_2d.width" );
	stock::text height = retaking_value ( in, "tile_map_2d", "tile_map_2d.height" );
	stock::text cell = retaking_value ( in, "tile_map_2d", "tile_map_2d.cell" );
	stock::text place = retaking_value ( in, "position", "position.value" );
	stock::text grid = retaking_value ( in, "tile_map_2d", "tile_map_2d.grid" );
	stock::text cells = retaking_value ( in, "tile_map_2d", "tile_map_2d.cells" );
	int32_t mark = cells.find ( "\"" );
	int32_t end = cells.find_last ( '"' );
	int32_t space = cell.find ( " " );
	int32_t next = place.find ( " " );

	stock::scan_number ( width.get ( ), width.size ( ), out.width );
	stock::scan_number ( height.get ( ), height.size ( ), out.height );

	if ( space > 0 && next > 0 ) {

		stock::text rest = place.part ( next + 1, place.size ( ) - next - 1 );
		int32_t last = rest.find ( " " );

		stock::scan_real ( cell.get ( ), space, out.cell [ 0 ] );
		stock::scan_real ( cell.get ( ) + space + 1, cell.size ( ) - space - 1, out.cell [ 1 ] );
		stock::scan_real ( place.get ( ), next, out.from [ 0 ] );
		stock::scan_real ( rest.get ( ), last > 0 ? last : rest.size ( ), out.from [ 1 ] );

	}

	out.square = grid == "0";

	return mark >= 0 && end > mark && stock::hex_read ( cells.get ( ) + mark + 1, end - mark - 1, out.bytes ) && out.width > 0 && out.height > 0 && out.bytes.count ( ) >= TILING_HEAD + static_cast < int64_t > ( out.width ) * out.height * 2;

}

uint32_t workshop::retaking_cell ( const retaking_cells& in, int32_t x, int32_t y ) {

	if ( x < 0 || y < 0 || x >= in.width || y >= in.height )
		return 0;

	int32_t at = y * in.width + x;
	int32_t count = in.width * in.height;
	uint32_t turn = in.bytes.count ( ) >= TILING_HEAD + count * 3 ? in.bytes [ TILING_HEAD + count * 2 + at ] : 0u;

	return stock::read_le16 ( in.bytes.data ( ) + TILING_HEAD + at * 2 ) | turn << 16;

}

int32_t workshop::retaking_cells_join ( const retaking_cells& base, const retaking_cells& mine, const retaking_cells& now, bool take, stock::text& out ) {

	int32_t count = now.width * now.height;
	int32_t aside = 0;
	int32_t up = 0;
	int32_t kept = 0;
	bool flipped = false;
	stock::list < uint8_t > made;

	if ( now.cell [ 0 ] > 0.0 && now.cell [ 1 ] > 0.0 ) {

		aside = static_cast < int32_t > ( stock::clamp ( stock::floor ( ( now.from [ 0 ] - base.from [ 0 ] ) / now.cell [ 0 ] + 0.5 ), -65536.0, 65536.0 ) );
		up = static_cast < int32_t > ( stock::clamp ( stock::floor ( ( now.from [ 1 ] - base.from [ 1 ] ) / now.cell [ 1 ] + 0.5 ), -65536.0, 65536.0 ) );

	}

	made.fill ( TILING_HEAD + count * 3, 0 );
	stock::write_le16 ( made.data ( ), static_cast < uint16_t > ( now.width ) );
	stock::write_le16 ( made.data ( ) + 2, static_cast < uint16_t > ( now.height ) );

	for ( int32_t y = 0; y < now.height; y++ ) {

		for ( int32_t x = 0; x < now.width; x++ ) {

			uint32_t first = retaking_cell ( base, x + aside, y + up );
			uint32_t own = retaking_cell ( mine, x + aside, y + up );
			uint32_t other = retaking_cell ( now, x, y );
			bool clashes = !( own == first ) && !( other == first ) && !( own == other );
			uint32_t value = own == first || ( clashes && take ) ? other : own;

			kept += clashes && !take ? 1 : 0;
			stock::write_le16 ( made.data ( ) + TILING_HEAD + ( y * now.width + x ) * 2, static_cast < uint16_t > ( value & 65535u ) );
			made [ TILING_HEAD + count * 2 + y * now.width + x ] = static_cast < uint8_t > ( value >> 16 );
			flipped = flipped || value >> 16 != 0;

		}

	}

	if ( !flipped )
		made.cut ( TILING_HEAD + count * 2 );

	out = stock::hex_write ( made.data ( ), made.count ( ) );

	return kept;

}

int32_t workshop::retaking_paint ( const stock::text& mine, bool take, stock::text& base, stock::text& now ) {

	content::joint_text sides [ 3 ];
	stock::table < stock::text, stock::text > lines;
	int32_t kept = 0;

	content::joining_split ( base, true, sides [ 0 ] );
	content::joining_split ( mine, true, sides [ 1 ] );
	content::joining_split ( now, true, sides [ 2 ] );

	for ( const content::joint_entity& one : sides [ 2 ].entities ) {

		const content::joint_entity* before = content::joining_find ( sides [ 0 ], one.name );
		const content::joint_entity* own = content::joining_find ( sides [ 1 ], one.name );
		retaking_cells maps [ 3 ];
		stock::text cells;

		if ( !retaking_cells_read ( before, maps [ 0 ] ) || !retaking_cells_read ( own, maps [ 1 ] ) || !retaking_cells_read ( &one, maps [ 2 ] ) || maps [ 0 ].width != maps [ 1 ].width || maps [ 0 ].height != maps [ 1 ].height )
			continue;

		bool same = maps [ 0 ].width == maps [ 2 ].width && maps [ 0 ].height == maps [ 2 ].height;

		if ( !same && !( maps [ 0 ].square && maps [ 1 ].square && maps [ 2 ].square ) )
			continue;

		kept += retaking_cells_join ( maps [ 0 ], maps [ 1 ], maps [ 2 ], take, cells );

		stock::text key ( "tile_map_2d.cells" );
		stock::text part ( "tile_map_2d" );
		stock::text now_line = content::joining_field ( content::joining_part ( &one, part ), key )->line;
		stock::text base_line = content::joining_field ( content::joining_part ( before, part ), key )->line;
		stock::text own_line = content::joining_field ( content::joining_part ( own, part ), key )->line;

		lines.set ( stock::writer ( ).add ( "now " ).add ( now_line ).take ( ), stock::writer ( ).add ( one.name ).add ( " tile_map_2d.cells \"" ).add ( cells ).letter ( '"' ).take ( ) );
		lines.set ( stock::writer ( ).add ( "base " ).add ( base_line ).take ( ), own_line );

	}

	stock::text* texts [ 2 ] = { &base, &now };
	const char* heads [ 2 ] = { "base ", "now " };

	for ( int32_t i = 0; i < 2 && !lines.empty ( ); i++ ) {

		stock::writer out;
		int32_t start = 0;

		while ( start < texts [ i ]->size ( ) ) {

			int32_t end = start;

			while ( end < texts [ i ]->size ( ) && ( *texts [ i ] ) [ end ] != '\n' )
				end++;

			stock::text line = texts [ i ]->part ( start, end - start );
			const stock::text* other = line.find ( " tile_map_2d.cells " ) > 0 ? lines.find ( stock::writer ( ).add ( heads [ i ] ).add ( line ).take ( ) ) : nullptr;

			out.add ( other ? *other : line ).letter ( '\n' );
			start = end + 1;

		}

		*texts [ i ] = out.take ( );

	}

	return kept;

}