#include "graphics/noticing/noticing.h"

graphics::canvas_mark graphics::noticing_canvas ( const canvas& paint ) {

	canvas_mark made;

	made.flat = noticing_list ( paint.shapes.requests, made.flat );
	made.flat = noticing_list ( paint.solids.vertices, made.flat );
	made.flat = noticing_list ( paint.skins.vertices, made.flat );
	made.flat = noticing_list ( paint.items, made.flat );
	made.flat = noticing_sprites ( paint.sprites, made.flat );
	made.flat = noticing_sprites ( paint.crisp, made.flat );
	made.flat = noticing_sprites ( paint.text.sprites, made.flat );

	for ( int32_t i = 0; i < paint.scene_count; i++ )
		made.scenes = noticing_scene ( paint.scenes [ i ].view, made.scenes );

	return made;

}

uint64_t graphics::noticing_sprites ( const sprite_drawer& from, uint64_t mark ) {

	for ( const sprite& each : from.requests ) {

		const float seen [ 13 ] = {
			each.source [ 0 ], each.source [ 1 ], each.source [ 2 ], each.source [ 3 ],
			each.position [ 0 ], each.position [ 1 ], each.size [ 0 ], each.size [ 1 ], each.angle,
			each.tint [ 0 ], each.tint [ 1 ], each.tint [ 2 ], each.tint [ 3 ]
		};

		mark = stock::hash_bytes ( seen, sizeof ( seen ), mark + each.page.value );

	}

	return mark + 1;

}

uint64_t graphics::noticing_items ( const stock::list < mesh_item >& items, uint64_t mark ) {

	for ( const mesh_item& each : items ) {

		const float seen [ 10 ] = {
			each.color [ 0 ], each.color [ 1 ], each.color [ 2 ], each.color [ 3 ],
			each.metal, each.rough, each.clip_time, each.fill, each.lean [ 0 ], each.lean [ 1 ]
		};

		mark = stock::hash_bytes ( each.model, sizeof ( each.model ), mark + 1 );
		mark = stock::hash_bytes ( seen, sizeof ( seen ), mark );
		mark = stock::hash_bytes ( each.pose.data ( ), static_cast < int64_t > ( each.pose.count ( ) ) * static_cast < int64_t > ( sizeof ( stock::transform ) ), mark );

	}

	return mark + 1;

}

uint64_t graphics::noticing_scene ( const scene_view& view, uint64_t mark ) {

	mark = stock::hash_bytes ( view.view_projection, sizeof ( view.view_projection ), mark + 1 );
	mark = stock::hash_bytes ( view.eye, sizeof ( view.eye ), mark );
	mark = stock::hash_bytes ( &view.time, sizeof ( view.time ), mark );
	mark = stock::hash_bytes ( view.light.sun, sizeof ( view.light.sun ), mark );
	mark = stock::hash_bytes ( view.light.sun_color, sizeof ( view.light.sun_color ), mark );
	mark = stock::hash_bytes ( view.light.ambient, sizeof ( view.light.ambient ), mark );
	mark = noticing_list ( view.lines, mark );
	mark = noticing_list ( view.over_lines, mark );
	mark = noticing_items ( view.items, mark );

	return noticing_items ( view.over_items, mark );

}