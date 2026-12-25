#include "graphics/showing/showing.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"

void graphics::showing_filter ( canvas& paint, const vision_filter& filter, float x, float y, float width, float height ) {

	if ( !vision_wanted ( filter ) )
		return;

	vision_box one;
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;

	canvas_place ( paint, x, y, left, top );
	canvas_place ( paint, x + width, y + height, right, bottom );
	one.filter = filter;
	one.place [ 0 ] = static_cast < int32_t > ( stock::round ( left ) );
	one.place [ 1 ] = static_cast < int32_t > ( stock::round ( top ) );
	one.place [ 2 ] = static_cast < int32_t > ( stock::round ( right ) ) - one.place [ 0 ];
	one.place [ 3 ] = static_cast < int32_t > ( stock::round ( bottom ) ) - one.place [ 1 ];
	paint.visions.push ( one );

}

bool graphics::showing_draw ( canvas& paint, gpu::commands list, gpu::texture into, const float* clear, const char* name ) {

	bool filtered = !paint.visions.empty ( ) && vision_ready ( paint.vision, paint.on, paint.format, paint.width, paint.height );
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( paint.on, filtered ? paint.vision.picture : into );

	for ( int32_t c = 0; c < 4; c++ )
		pass.colors [ 0 ].clear.real [ c ] = clear ? clear [ c ] : c == 3 ? 1.0f : 0.0f;

	pass.color_count = 1;
	pass.width = paint.width;
	pass.height = paint.height;
	pass.name = name;

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool fine = canvas_draw ( paint, list );

	gpu::pass_end ( list );

	return fine && ( !filtered || vision_draw ( paint.vision, list, into, paint.visions.data ( ), paint.visions.count ( ) ) );

}