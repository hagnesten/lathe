#include "graphics/turning/turning.h"
#include "gpu/formats/formats.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "graphics/modeling/modeling.h"
#include "graphics/picturing/picturing.h"
#include "models/loading/loading.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool graphics::turning_load ( const turning_request& asked, models::model& out, stock::text& why ) {

	stock::text full = stock::path_join ( asked.root, asked.model );

	if ( asked.model.empty ( ) ) {

		why = stock::text ( "no model is named" );

		return false;

	}

	return models::model_load ( full, out, why );

}

graphics::turning_basis graphics::turning_view_basis ( float yaw, float pitch ) {

	turning_basis made;
	float a = yaw * stock::pi_float / 180.0f;
	float b = stock::clamp ( pitch, -89.0f, 89.0f ) * stock::pi_float / 180.0f;
	stock::vector3 back = { stock::sin ( a ) * stock::cos ( b ), stock::sin ( b ), stock::cos ( a ) * stock::cos ( b ) };

	made.forward = -back;
	made.right = stock::normalize ( stock::cross ( made.forward, { 0.0f, 1.0f, 0.0f } ) );
	made.up = stock::cross ( made.right, made.forward );

	return made;

}

void graphics::turning_posed ( const models::model& data, const models::model_clip* clip, float time, stock::list < stock::vector3 >& out ) {

	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	stock::list < uint8_t > done;
	int32_t joints_of = -1;
	bool bound = data.binds.count ( ) == data.vertices.count ( );

	out.clear ( );
	done.fill ( data.vertices.count ( ), 0 );
	models::model_pose ( data.nodes, clip, time, deltas );

	for ( const models::model_part& part : data.parts ) {

		bool skinned = bound && part.skin >= 0 && part.skin < data.skins.count ( );

		if ( skinned && joints_of != part.skin ) {

			models::model_skin_matrices ( data.skins [ part.skin ], data.nodes, deltas, joints );
			joints_of = part.skin;

		}

		for ( int32_t i = part.first_index; i < part.first_index + part.index_count && i < data.indices.count ( ); i++ ) {

			uint32_t v = data.indices [ i ];

			if ( v >= static_cast < uint32_t > ( data.vertices.count ( ) ) || done [ v ] )
				continue;

			done [ v ] = 1;

			if ( skinned ) {

				models::model_vertex posed;

				models::model_skin_vertex ( data.binds [ v ], joints, posed );
				out.push ( { posed.position [ 0 ], posed.position [ 1 ], posed.position [ 2 ] } );

				continue;

			}

			stock::vector3 point = { data.vertices [ v ].position [ 0 ], data.vertices [ v ].position [ 1 ], data.vertices [ v ].position [ 2 ] };

			if ( part.node >= 0 && part.node < deltas.count ( ) )
				point = stock::transform_point ( deltas [ part.node ], point );

			out.push ( point );

		}

	}

}

bool graphics::turning_fit ( const models::model& data, const turning_request& asked, turning_frame& out, stock::text& why ) {

	out = turning_frame ( );

	if ( asked.cell < TURNING_CELL_LEAST || asked.cell > TURNING_CELL_MOST || !( asked.rate > 0.0f ) || asked.rate > TURNING_RATE_MOST || asked.yaws.empty ( ) || asked.yaws.count ( ) > TURNING_ANGLES_MOST || asked.clips.count ( ) > TURNING_CLIPS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a cell is " ).number ( TURNING_CELL_LEAST ).add ( " to " ).number ( TURNING_CELL_MOST ).add ( " pixels, the rate above 0 and at most " ).real ( TURNING_RATE_MOST ).add ( " a second, with 1 to " ).number ( TURNING_ANGLES_MOST ).add ( " angles and at most " ).number ( TURNING_CLIPS_MOST ).add ( " clips" ).get ( ) );

		return false;

	}

	stock::list < stock::text > clips = asked.clips;

	if ( clips.empty ( ) )
		for ( int32_t c = 0; c < data.clips.count ( ) && c < TURNING_CLIPS_MOST; c++ )
			clips.push ( data.clips [ c ].name );

	if ( clips.empty ( ) )
		clips.push ( stock::text ( ) );

	stock::list < const models::model_clip* > found;

	for ( const stock::text& name : clips ) {

		int32_t at = name.empty ( ) ? -1 : models::model_clip_find ( data, name );

		if ( !name.empty ( ) && at < 0 ) {

			why = stock::text ( stock::writer ( ).add ( "the model has no clip named " ).add ( name ).get ( ) );

			return false;

		}

		const models::model_clip* clip = at >= 0 ? &data.clips [ at ] : nullptr;
		float length = clip ? clip->length : 0.0f;
		int32_t frames = clip ? stock::clamp ( static_cast < int32_t > ( stock::ceil ( length * asked.rate - 0.001f ) ), 1, TURNING_FRAMES_MOST ) : 1;

		found.push ( clip );

		for ( float yaw : asked.yaws ) {

			turning_row row;

			row.clip = name;
			row.yaw = yaw;
			row.frames = frames;
			row.length = length;
			out.rows.push ( row );
			out.columns = stock::max ( out.columns, frames );

		}

	}

	if ( out.columns * asked.cell > TURNING_SHEET_MOST || out.rows.count ( ) * asked.cell > TURNING_SHEET_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the sheet would be " ).number ( out.columns * asked.cell ).letter ( 'x' ).number ( out.rows.count ( ) * asked.cell ).add ( " pixels, more than " ).number ( TURNING_SHEET_MOST ).add ( " a side" ).get ( ) );

		return false;

	}

	stock::list < turning_basis > bases;

	for ( float yaw : asked.yaws )
		bases.push ( turning_view_basis ( yaw, asked.pitch ) );

	stock::list < stock::vector3 > points;
	float across = 0.0f;
	float top = 0.0f;
	float bottom = 0.0f;
	float near = stock::float_infinity;
	float far = -stock::float_infinity;
	float reach = 0.0f;
	bool any = false;

	for ( int32_t c = 0; c < found.count ( ); c++ ) {

		int32_t frames = out.rows [ c * asked.yaws.count ( ) ].frames;

		for ( int32_t k = 0; k < frames; k++ ) {

			turning_posed ( data, found [ c ], static_cast < float > ( k ) / asked.rate, points );

			for ( const turning_basis& basis : bases ) {

				for ( const stock::vector3& point : points ) {

					float x = stock::dot ( point, basis.right );
					float y = stock::dot ( point, basis.up );
					float z = stock::dot ( point, basis.forward );

					across = stock::max ( across, stock::abs ( x ) );
					top = stock::max ( top, y );
					bottom = stock::min ( bottom, y );
					near = stock::min ( near, z );
					far = stock::max ( far, z );
					reach = stock::max ( reach, stock::length ( point ) );
					any = true;

				}

			}

		}

	}

	float span = stock::max ( across * 2.0f, top - bottom );

	if ( !any || !( span > 0.0f ) || !stock::is_finite ( span ) ) {

		why = stock::text ( "the model has nothing to draw" );

		return false;

	}

	float side = static_cast < float > ( asked.cell );
	float usable = side - TURNING_MARGIN * 2.0f - 1.0f;

	out.scale = usable / span;
	out.origin [ 0 ] = side * 0.5f;
	out.origin [ 1 ] = stock::round ( TURNING_MARGIN + 0.5f + ( usable - ( top - bottom ) * out.scale ) * 0.5f + top * out.scale );
	out.near = near;
	out.far = stock::max ( far, near + 0.001f );
	out.reach = stock::max ( reach, 0.001f );

	return true;

}

void graphics::turning_matrix ( const turning_request& asked, const turning_frame& frame, float yaw, float* view_projection, float* eye ) {

	turning_basis basis = turning_view_basis ( yaw, asked.pitch );
	float distance = frame.reach + 1.0f;
	stock::vector3 from = basis.forward * -distance;
	stock::matrix4 look = stock::look_at ( from, { 0.0f, 0.0f, 0.0f }, basis.up );
	float side = static_cast < float > ( asked.cell );
	float left = -frame.origin [ 0 ] / frame.scale;
	float right = ( side - frame.origin [ 0 ] ) / frame.scale;
	float top = frame.origin [ 1 ] / frame.scale;
	float bottom = -( side - frame.origin [ 1 ] ) / frame.scale;
	stock::matrix4 lens = stock::orthographic ( left, right, bottom, top, distance - frame.reach - 0.5f, distance + frame.reach + 0.5f );
	stock::matrix4 both = lens * look;

	stock::vector3 far = basis.forward * -TURNING_EYE_FAR;

	stock::bytes_copy ( view_projection, &both, 64 );
	eye [ 0 ] = far.x;
	eye [ 1 ] = far.y;
	eye [ 2 ] = far.z;

}

void graphics::turning_light ( const turning_frame& frame, float yaw, float pitch, int32_t output, mesh_light& out ) {

	turning_basis basis = turning_view_basis ( yaw, pitch );
	stock::vector3 sun = stock::normalize ( basis.right * 0.45f - basis.up * 0.65f + basis.forward * 0.6f );

	out = mesh_light ( );
	out.output = output;
	out.sun [ 0 ] = sun.x;
	out.sun [ 1 ] = sun.y;
	out.sun [ 2 ] = sun.z;

	for ( int32_t c = 0; c < 3; c++ ) {

		out.sun_color [ c ] = 1.0f;
		out.ambient [ c ] = TURNING_AMBIENT;

	}

	out.output_axis [ 0 ] = basis.forward.x;
	out.output_axis [ 1 ] = basis.forward.y;
	out.output_axis [ 2 ] = basis.forward.z;
	out.output_axis [ 3 ] = frame.near;
	out.output_scale = 1.0f / ( frame.far - frame.near );

}

bool graphics::turning_pass ( mesh_drawer& drawer, const turning_request& asked, const turning_frame& frame, int32_t output, stock::list < float >& out, stock::text& why ) {

	gpu::device on = drawer.on;
	int32_t width = frame.columns * asked.cell;
	int32_t height = frame.rows.count ( ) * asked.cell;
	gpu::texture_desc color_desc;
	gpu::texture_desc depth_desc;
	gpu::buffer_desc back_desc;

	color_desc.width = width;
	color_desc.height = height;
	color_desc.pixels = gpu::format::RGBA16_FLOAT;
	color_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	color_desc.name = "turned color";
	depth_desc.width = width;
	depth_desc.height = height;
	depth_desc.pixels = gpu::format::D32_FLOAT;
	depth_desc.uses = GPU_TEXTURE_DEPTH_TARGET;
	depth_desc.name = "turned depth";
	back_desc.size = static_cast < int64_t > ( width ) * height * 8;
	back_desc.uses = GPU_BUFFER_COPY_TARGET;
	back_desc.memory = gpu::memory_kind::READBACK;

	gpu::texture color = gpu::texture_make ( on, color_desc );
	gpu::texture depth = gpu::texture_make ( on, depth_desc );
	gpu::buffer back = gpu::buffer_make ( on, back_desc );
	bool fine = color.value && depth.value && back.value;
	stock::list < uint8_t > bytes;

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		drawer.content_root = asked.root;
		drawer.patient = true;
		fine = meshes_fill ( drawer, list );

		int32_t slot = modeling_file ( drawer, asked.model );

		if ( slot < 0 ) {

			int32_t failed = modeling_find ( drawer, asked.model );

			why = failed >= 0 && !drawer.files [ failed ].problem.empty ( ) ? drawer.files [ failed ].problem : stock::text ( "the model could not be read" );
			fine = false;

		}

		fine = fine && modeling_upload ( drawer, list ) && picturing_upload ( drawer, list );
		pass.colors [ 0 ].target = gpu::texture_view ( on, color );
		pass.color_count = 1;
		pass.depth.target = gpu::texture_view ( on, depth );
		pass.depth.clear.depth = 0.0f;
		pass.width = width;
		pass.height = height;
		pass.name = "turned sprites";
		fine = fine && gpu::pass_begin ( list, pass );

		for ( int32_t r = 0; fine && r < frame.rows.count ( ); r++ ) {

			const turning_row& row = frame.rows [ r ];
			float view_projection [ 16 ] = { };
			float eye [ 3 ] = { };
			mesh_light light;

			turning_matrix ( asked, frame, row.yaw, view_projection, eye );
			turning_light ( frame, row.yaw, asked.pitch, output, light );

			for ( int32_t k = 0; fine && k < row.frames; k++ ) {

				mesh_item item;

				item.file = asked.model;
				item.animated = !row.clip.empty ( );
				item.clip = row.clip;
				item.clip_time = static_cast < float > ( k ) / asked.rate;
				item.loop = true;
				gpu::viewport_set ( list, static_cast < float > ( k * asked.cell ), static_cast < float > ( r * asked.cell ), static_cast < float > ( asked.cell ), static_cast < float > ( asked.cell ) );
				gpu::scissor_set ( list, k * asked.cell, r * asked.cell, asked.cell, asked.cell );
				fine = meshes_draw ( drawer, list, view_projection, eye, static_cast < float > ( asked.cell ), light, nullptr, &item, 1 );

			}

		}

		gpu::pass_end ( list );
		region.width = width;
		region.height = height;
		fine = fine && gpu::copy_to_buffer ( list, color, back, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		bytes.resize ( static_cast < int32_t > ( back_desc.size ) );
		fine = fine && gpu::read ( on, back, ticket, 0, bytes.data ( ), back_desc.size, true );

	}

	if ( !fine && why.empty ( ) )
		why = !drawer.problem.empty ( ) ? drawer.problem : stock::text ( "the turned sheet could not be drawn" );

	gpu::texture_destroy ( on, color );
	gpu::texture_destroy ( on, depth );
	gpu::buffer_destroy ( on, back );

	if ( !fine )
		return false;

	out.resize ( width * height * 4 );

	for ( int32_t i = 0; i < width * height * 4; i++ ) {

		uint16_t half = 0;

		stock::bytes_copy ( &half, bytes.data ( ) + i * 2, 2 );
		out [ i ] = stock::half_to_float ( half );

	}

	return true;

}

bool graphics::turning_draw ( gpu::device on, const turning_request& asked, const turning_frame& frame, turning_sheet& out, stock::text& why ) {

	mesh_drawer drawer;
	stock::list < float > shown;
	stock::list < float > facing;
	stock::list < float > far;

	out = turning_sheet ( );

	if ( !meshes_begin ( drawer, on, gpu::format::RGBA16_FLOAT, gpu::format::D32_FLOAT ) ) {

		why = drawer.problem;
		meshes_end ( drawer );

		return false;

	}

	bool fine = turning_pass ( drawer, asked, frame, asked.lit ? MESH_OUTPUT_LIT : MESH_OUTPUT_ALBEDO, shown, why ) && turning_pass ( drawer, asked, frame, MESH_OUTPUT_NORMAL, facing, why ) && turning_pass ( drawer, asked, frame, MESH_OUTPUT_DEPTH, far, why );

	meshes_end ( drawer );

	if ( !fine )
		return false;

	out.width = frame.columns * asked.cell;
	out.height = frame.rows.count ( ) * asked.cell;
	out.color.resize ( out.width * out.height * 4 );
	out.normal.resize ( out.width * out.height * 4 );
	out.depth.resize ( out.width * out.height * 4 );

	for ( int32_t y = 0; y < out.height; y++ ) {

		const turning_row& row = frame.rows [ y / asked.cell ];
		turning_basis basis = turning_view_basis ( row.yaw, asked.pitch );

		for ( int32_t x = 0; x < out.width; x++ ) {

			int32_t at = ( y * out.width + x ) * 4;
			bool covered = shown [ at + 3 ] >= TURNING_SPLIT;
			stock::vector3 n = { facing [ at ] * 2.0f - 1.0f, facing [ at + 1 ] * 2.0f - 1.0f, facing [ at + 2 ] * 2.0f - 1.0f };
			float size = stock::length ( n );

			n = size > 0.0f ? n / size : stock::vector3 { 0.0f, 0.0f, 0.0f };

			for ( int32_t c = 0; c < 3; c++ )
				out.color [ at + c ] = covered ? gpu::format_srgb_encode ( shown [ at + c ] ) : 0.0f;

			out.color [ at + 3 ] = covered ? 1.0f : 0.0f;
			out.normal [ at ] = covered ? stock::dot ( n, basis.right ) : 0.0f;
			out.normal [ at + 1 ] = covered ? stock::dot ( n, basis.up ) : 0.0f;
			out.normal [ at + 2 ] = covered ? -stock::dot ( n, basis.forward ) : 1.0f;
			out.normal [ at + 3 ] = out.color [ at + 3 ];
			out.depth [ at ] = covered ? stock::clamp ( far [ at ], 0.0f, 1.0f ) : 1.0f;
			out.depth [ at + 1 ] = out.depth [ at ];
			out.depth [ at + 2 ] = out.depth [ at ];
			out.depth [ at + 3 ] = out.color [ at + 3 ];

		}

	}

	return true;

}