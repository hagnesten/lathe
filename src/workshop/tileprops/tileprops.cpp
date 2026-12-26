#include "workshop/tileprops/tileprops.h"
#include "animation/channels/channels.h"
#include "animation/clips/clips.h"
#include "sdk/lathe/lathe.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/tilerules/tilerules.h"

bool workshop::tileprops_picture ( const levels_run& run, const maps::map_tile_picture& shown, stock::text& out ) {

	if ( !making_relative ( run.root, shown.image, out ) )
		return false;

	if ( shown.cut )
		out = stock::writer ( ).add ( out ).add ( "#rect=" ).number ( shown.left ).letter ( ',' ).number ( shown.top ).letter ( ',' ).number ( shown.width ).letter ( ',' ).number ( shown.height ).take ( );

	return true;

}

void workshop::tileprops_parallax ( const levels_run& run, const maps::map_layer& layer, double x, double y, entity_filler& made ) {

	const maps::map_document& map = *run.document;
	const maps::map_level* level = map.format == "ldtk" && layer.level >= 0 && layer.level < map.levels.count ( ) ? &map.levels [ layer.level ] : nullptr;
	double middle_x = level ? level->width * 0.5 : map.origin_x;
	double middle_y = level ? level->height * 0.5 : map.origin_y;

	if ( layer.parallax_x == 1.0 && layer.parallax_y == 1.0 )
		return;

	for ( int32_t at = layer.parent; at >= 0; at = map.layers [ at ].parent ) {

		x += map.layers [ at ].offset_x;
		y += map.layers [ at ].offset_y;

	}

	made.pair ( "parallax_2d.share", layer.parallax_x, layer.parallax_y ).pair ( "parallax_2d.from", ( middle_x - x ) / run.pixels, ( y - middle_y ) / run.pixels );

}

uint64_t workshop::tileprops_clip ( levels_run& run, int32_t set, uint32_t gid ) {

	const maps::map_document& map = *run.document;
	const maps::map_tile* tile = maps::map_tile_of ( map, gid );
	uint32_t plain = gid & MAP_GID_MASK;
	animation::clip_track track;
	stock::list < animation::clip_track > tracks;
	stock::list < stock::text > names;
	stock::list < uint8_t > bytes;
	int64_t time = 0;

	if ( !tile || tile->steps.empty ( ) )
		return 0;

	for ( const levels_clip& known : run.clips )
		if ( known.gid == plain )
			return known.id;

	track.channel = CHANNELS_PICTURE;

	for ( const maps::map_step& step : tile->steps ) {

		const maps::map_tile_picture* shown = maps::map_tile_picture_of ( map, set, static_cast < uint32_t > ( map.tilesets [ set ].first + step.tile ) );
		stock::text picture;
		animation::clip_key key;

		if ( step.time <= 0 )
			continue;

		if ( !shown || !tileprops_picture ( run, *shown, picture ) ) {

			levels_note ( run, stock::writer ( ).add ( "a moving tile of " ).add ( map.tilesets [ set ].name ).add ( " stands still, because one of its pictures cannot be used" ).take ( ) );
			run.clips.push ( { plain, 0 } );

			return 0;

		}

		int32_t name = names.find ( picture );

		if ( name < 0 ) {

			name = names.count ( );
			names.push ( picture );

		}

		key.time = static_cast < float > ( static_cast < double > ( time ) / 1000.0 );
		key.value = static_cast < float > ( name );
		key.curve = CLIPS_STEP;
		track.keys.push ( key );
		time += step.time;

	}

	if ( track.keys.empty ( ) || static_cast < double > ( time ) / 1000.0 > static_cast < double > ( CLIPS_LENGTH_MOST ) ) {

		run.clips.push ( { plain, 0 } );

		return 0;

	}

	uint64_t id = journal_create ( *run.at->doc );
	entity_filler made ( *run.at->doc, id );

	tracks.push ( stock::move ( track ) );
	animation::clips_encode ( tracks, bytes );
	made.text ( "name.value", stock::writer ( ).add ( stock::path_stem ( names [ 0 ] ) ).add ( " clip" ).take ( ) );
	made.bytes ( "clip_2d.tracks", bytes ).text ( "clip_2d.names", animation::clips_names_join ( names ) );
	made.real ( "clip_2d.length", static_cast < double > ( time ) / 1000.0 ).real ( "clip_2d.rate", TILEPROPS_RATE ).under ( run.top, TILEPROPS_LAST );
	run.clips.push ( { plain, made.fine ? id : 0 } );

	return made.fine ? id : 0;

}

void workshop::tileprops_moves ( levels_run& run, int32_t set, uint32_t gid, entity_filler& made ) {

	uint64_t clip = tileprops_clip ( run, set, gid );

	if ( clip )
		made.link ( "animator_2d.clip", clip );

}

bool workshop::tileprops_box ( const maps::map_object& shape ) {

	return shape.shape == maps::map_shape::RECTANGLE && shape.rotation == 0.0;

}

bool workshop::tileprops_shape ( const levels_run& run, const maps::map_object& shape, const maps::map_tile_picture& shown, bool across, bool down, entity_filler& made ) {

	stock::list < maps::map_point > points;
	double side_x = across ? -1.0 : 1.0;
	double side_y = down ? 1.0 : -1.0;
	stock::writer letters;

	tilerules_points ( shape, points );

	for ( maps::map_point& one : points ) {

		one.x = ( one.x - shown.width * 0.5 ) * side_x / run.pixels;
		one.y = ( one.y - shown.height * 0.5 ) * side_y / run.pixels;

	}

	if ( points.count ( ) < 3 || points.count ( ) > LATHE_OUTLINE_POINTS )
		return false;

	if ( tileprops_box ( shape ) ) {

		made.pair ( "collider_2d.size", shape.width / run.pixels, shape.height / run.pixels );
		made.pair ( "collider_2d.center", ( points [ 0 ].x + points [ 2 ].x ) * 0.5, ( points [ 0 ].y + points [ 2 ].y ) * 0.5 );

		return true;

	}

	for ( int32_t i = 0; i < LATHE_OUTLINE_POINTS; i++ ) {

		maps::map_point one = i < points.count ( ) ? points [ i ] : maps::map_point ( );

		letters.real ( one.x ).letter ( ' ' ).real ( one.y ).letter ( ' ' );

	}

	made.set ( "outline_2d.points", letters.get ( ) ).number ( "outline_2d.count", points.count ( ) );
	made.number ( "collider_2d.shape", lathe::COLLIDER_2D_OUTLINE );

	return true;

}

bool workshop::tileprops_shapes ( levels_run& run, int32_t set, uint32_t gid, bool across, bool down, entity_filler& made ) {

	const maps::map_tile* tile = maps::map_tile_of ( *run.document, gid );
	const maps::map_tile_picture* shown = maps::map_tile_picture_of ( *run.document, set, gid );
	int32_t put = 0;
	bool fine = made.fine;

	for ( int32_t i = 0; tile && shown && fine && i < tile->shapes.count ( ); i++ ) {

		const maps::map_object& shape = tile->shapes [ i ];
		stock::list < maps::map_point > points;

		tilerules_points ( shape, points );

		if ( points.count ( ) < 3 || !( shape.shape == maps::map_shape::POLYGON || ( shape.width > 0.0 && shape.height > 0.0 ) ) )
			continue;

		if ( points.count ( ) > LATHE_OUTLINE_POINTS ) {

			levels_note ( run, stock::writer ( ).add ( "a tile of " ).add ( run.document->tilesets [ set ].name ).add ( " has a shape of more than " ).number ( LATHE_OUTLINE_POINTS ).add ( " corners, which is left out" ).take ( ) );

			continue;

		}

		if ( put == 0 ) {

			tileprops_shape ( run, shape, *shown, across, down, made );

		} else {

			entity_filler more ( *run.at->doc, journal_create ( *run.at->doc ) );

			more.text ( "name.value", stock::writer ( ).add ( "Shape " ).number ( put + 1 ).take ( ) ).place ( "position.value", 0.0, 0.0, 0.0 );
			tileprops_shape ( run, shape, *shown, across, down, more );
			fine = more.under ( made.id, put - 1 ).fine;

		}

		put++;

	}

	return fine && made.fine;

}