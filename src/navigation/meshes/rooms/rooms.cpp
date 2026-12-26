#include "navigation/meshes/rooms/rooms.h"
#include "stock/math/scalar/scalar.h"

void navigation::rooms_build ( mesh& of ) {

	stock::list < int32_t > members;
	stock::list < int32_t > firsts;
	stock::list < room_door > doors;

	of.rooms.clear ( );
	of.doors.clear ( );

	for ( mesh_polygon& one : of.polygons )
		one.room = MESH_NONE;

	for ( int32_t p = 0; p < of.polygons.count ( ); p++ ) {

		if ( of.polygons [ p ].room != MESH_NONE )
			continue;

		mesh_room made;

		made.polygon = p;
		firsts.push ( members.count ( ) );
		rooms_flood ( of, p, of.rooms.count ( ), members );
		of.rooms.push ( made );

	}

	firsts.push ( members.count ( ) );

	for ( int32_t r = 0; r < of.rooms.count ( ); r++ ) {

		stock::list < int32_t > own;

		own.add ( members.data ( ) + firsts [ r ], firsts [ r + 1 ] - firsts [ r ] );
		rooms_doors ( of, own, r, doors );
		of.rooms [ r ].first = of.doors.count ( );
		of.rooms [ r ].count = doors.count ( );

		for ( const room_door& one : doors ) {

			mesh_door made;

			made.to = one.to;
			made.polygon = one.polygon;
			made.at = one.at;
			of.doors.push ( made );

		}

	}

}

void navigation::rooms_flood ( mesh& of, int32_t from, int32_t room, stock::list < int32_t >& members ) {

	int32_t first = members.count ( );

	of.polygons [ from ].room = room;
	members.push ( from );

	for ( int32_t i = first; i < members.count ( ); i++ ) {

		const mesh_polygon& one = of.polygons [ members [ i ] ];

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			const mesh_link& link = of.links [ one.links_first + l ];

			if ( link.kind != MESH_LINK_EDGE || link.to < 0 || of.polygons [ link.to ].room != MESH_NONE || of.polygons [ link.to ].area != one.area )
				continue;

			of.polygons [ link.to ].room = room;
			members.push ( link.to );

		}

	}

}

void navigation::rooms_doors ( mesh& of, const stock::list < int32_t >& members, int32_t room, stock::list < room_door >& doors ) {

	doors.clear ( );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t p : members ) {

			const mesh_polygon& one = of.polygons [ p ];

			for ( int32_t l = 0; l < one.links_count; l++ ) {

				const mesh_link& link = of.links [ one.links_first + l ];
				int32_t to = link.to >= 0 ? of.polygons [ link.to ].room : room;
				stock::vector3 middle = ( link.left + link.right ) * 0.5f;
				float wide = stock::length ( link.right - link.left ) + MESH_TOUCH;
				int32_t found = MESH_NONE;

				if ( to == room )
					continue;

				for ( int32_t d = 0; d < doors.count ( ); d++ )
					found = doors [ d ].to == to ? d : found;

				if ( found == MESH_NONE ) {

					room_door made;

					made.to = to;
					found = doors.count ( );
					doors.push ( made );

				}

				room_door& door = doors [ found ];

				if ( pass == 0 ) {

					door.sum = door.sum + middle * wide;
					door.wide += wide;

					continue;

				}

				float away = stock::length ( middle - door.sum / door.wide );

				if ( door.polygon != MESH_NONE && away >= door.nearest )
					continue;

				door.polygon = p;
				door.nearest = away;
				door.at = middle;

			}

		}

	}

}