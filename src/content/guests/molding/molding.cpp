#include "content/guests/molding/molding.h"
#include "models/glb/glb.h"
#include "stock/codecs/hex/hex.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t content::molding_file ( const guest_company& company, const guest_cast& cast, const guest_part& part, guest_link& link ) {

	link = casting_points ( cast, part, "m_Mesh" );

	const int32_t* found = company.census.known.find ( link.id );

	if ( link.file == 0 || !( link.id == guest_id ( ) ) || !part.from )
		return found ? *found : CENSUS_NONE;

	link = casting_link ( *part.from, sheets_child ( *part.from, part.node, "m_Mesh" ) );

	for ( int32_t i = 0; i < company.census.files.count ( ); i++ ) {

		const int32_t* sheet = company.sheet_at.find ( company.census.files [ i ].relative );

		if ( sheet && company.sheets [ *sheet ] == part.from )
			return i;

	}

	return CENSUS_NONE;

}

bool content::molding_holds ( guest_company& company, int32_t file, int64_t id ) {

	sheet* held = nullptr;
	stock::text why;

	if ( file < 0 )
		return false;

	if ( company.census.files [ file ].asset == asset_kind::MODEL )
		return true;

	if ( !casting_sheet ( company, company.census.files [ file ], held, why ) )
		return false;

	for ( const sheet_page& page : held->pages )
		if ( page.type == MOLDING_KIND && page.id == id )
			return true;

	return false;

}

void content::molding_look ( guest_company& company, int32_t file, guest_model& out ) {

	const guest_file& from = company.census.files [ file ];
	sheet* held = nullptr;
	models::model made;
	stock::list < uint8_t > beside;
	stock::text why;
	int32_t year = 0;

	if ( !casting_sheet ( company, from, held, why ) )
		return;

	stock::scan_number ( company.census.version.get ( ), company.census.version.size ( ), year );

	for ( const sheet_page& page : held->pages ) {

		if ( page.type != MOLDING_KIND || held->nodes [ page.root ].first < 0 )
			continue;

		mold in = { .held = *held, .root = held->nodes [ page.root ].first, .year = year, .node = made.nodes.count ( ), .out = made };
		stock::text name = sheets_text ( *held, sheets_child ( *held, in.root, "m_Name" ) );
		guest_shape shape;

		if ( name.empty ( ) )
			name = stock::text ( "Mesh" );

		shape.name = name;

		for ( int32_t i = 2, k = 0; k < out.shapes.count ( ); k++ ) {

			if ( !( out.shapes [ k ].name == shape.name ) )
				continue;

			shape.name = stock::writer ( ).add ( name ).letter ( ' ' ).number ( i++ ).take ( );
			k = -1;

		}

		shape.ids.push ( page.id );

		if ( !molding_mesh ( in, shape ) )
			continue;

		for ( const stock::text& look : shape.looks )
			out.looks.push ( look );

		out.shapes.push ( stock::move ( shape ) );

	}

	guest_mold& kept = company.molds.emplace ( );

	kept.file = file;
	out.file = stock::writer ( ).add ( from.relative.get ( ), from.relative.size ( ) - stock::path_extension ( from.relative ).size ( ) - 1 ).add ( MOLDING_ENDING ).take ( );
	kept.to = out.file;
	models::model_tangents ( made, 0, 0 );
	models::model_bounds ( made );
	out.fine = models::model_valid ( made, why ) && models::glb_write ( made, nullptr, kept.bytes, beside, why );

	if ( !out.fine )
		company.molds.pop ( );

}

bool content::molding_mesh ( mold& in, guest_shape& shape ) {

	models::model_node node;
	int32_t first = in.out.vertices.count ( );
	int32_t start = in.out.indices.count ( );
	bool pressed = sheets_whole ( in.held, sheets_child ( in.held, in.root, "m_MeshCompression" ), 0 ) != 0;

	if ( !( pressed ? molding_pressed ( in ) || molding_plain ( in ) : molding_plain ( in ) ) || in.out.vertices.count ( ) > MODEL_VERTICES_MOST ) {

		in.out.vertices.resize ( first );

		return false;

	}

	molding_parts ( in, shape );

	if ( in.out.indices.count ( ) == start ) {

		in.out.vertices.resize ( first );

		return false;

	}

	if ( !in.normals )
		models::model_normals ( in.out, first, start );

	node.name = shape.name;
	in.out.nodes.push ( node );
	molding_shapes ( in );

	return true;

}

bool content::molding_plain ( mold& in ) {

	int32_t data = sheets_child ( in.held, in.root, "m_VertexData" );
	int32_t bytes = sheets_child ( in.held, data, "_typelessdata" );
	int64_t count = sheets_whole ( in.held, sheets_child ( in.held, data, "m_VertexCount" ), 0 );
	stock::list < uint8_t > order;
	bool wide = sheets_whole ( in.held, sheets_child ( in.held, in.root, "m_IndexFormat" ), 0 ) != 0;
	int32_t step = wide ? 4 : 2;

	if ( bytes < 0 )
		bytes = sheets_child ( in.held, data, "m_DataSize" );

	if ( count < 1 || count > MODEL_VERTICES_MOST || !casting_bytes ( in.held, bytes, in.bytes ) || !casting_bytes ( in.held, sheets_child ( in.held, in.root, "m_IndexBuffer" ), order ) )
		return false;

	in.vertices = static_cast < int32_t > ( count );
	molding_channels ( in );

	float seen [ 4 ];

	if ( !molding_reads ( in, MOLDING_PLACE, in.vertices - 1, seen ) )
		return false;

	for ( int32_t i = 0; i + step <= order.count ( ); i += step )
		in.indices.push ( wide ? stock::read_le32 ( order.data ( ) + i ) : stock::read_le16 ( order.data ( ) + i ) );

	in.normals = molding_reads ( in, MOLDING_NORMAL, in.vertices - 1, seen );

	for ( int32_t i = 0; i < in.vertices; i++ ) {

		models::model_vertex& made = in.out.vertices.emplace ( );

		molding_reads ( in, MOLDING_PLACE, i, seen );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = k == 0 ? -seen [ k ] : seen [ k ];

		if ( molding_reads ( in, MOLDING_NORMAL, i, seen ) )
			for ( int32_t k = 0; k < 3; k++ )
				made.normal [ k ] = k == 0 ? -seen [ k ] : seen [ k ];

		if ( molding_reads ( in, MOLDING_UV, i, seen ) ) {

			made.uv [ 0 ] = seen [ 0 ];
			made.uv [ 1 ] = 1.0f - seen [ 1 ];

		}

		if ( molding_reads ( in, MOLDING_TINT, i, seen ) )
			for ( int32_t k = 0; k < 4; k++ )
				made.tint [ k ] = models::model_tint ( seen [ k ] );

	}

	return true;

}

void content::molding_channels ( mold& in ) {

	const int32_t old [ MOLDING_OLD_CHANNELS ] = { 0, 1, 3, 4, 5, 6, 7, 2 };
	const char* fields [ 4 ] = { "stream", "offset", "format", "dimension" };
	int32_t list = sheets_under ( in.held, in.root, "m_VertexData", "m_Channels" );
	bool newer = sheets_count ( in.held, list ) >= MOLDING_NEW_CHANNELS;
	int32_t index = 0;
	int64_t at = 0;

	for ( int32_t node = list < 0 ? SHEETS_NONE : in.held.nodes [ list ].first; node >= 0 && index < ( newer ? MOLDING_CHANNELS : MOLDING_OLD_CHANNELS ); node = in.held.nodes [ node ].next, index++ ) {

		int32_t values [ 4 ];

		for ( int32_t k = 0; k < 4; k++ )
			values [ k ] = static_cast < int32_t > ( stock::clamp ( sheets_whole ( in.held, sheets_child ( in.held, node, fields [ k ] ), 0 ), 0ll, 255ll ) );

		int32_t format = values [ 2 ];
		int32_t parts = values [ 3 ] & 15;

		if ( in.year < 2017 && format == 2 )
			parts = 4;

		if ( in.year < 2017 && format > 2 )
			format = format == 3 ? 6 : 10;
		else if ( in.year < 2019 && format > 2 )
			format--;

		if ( values [ 0 ] < MOLDING_STREAMS && format < MOLDING_FORMATS && parts <= 4 )
			in.channels [ newer ? index : old [ index ] ] = { values [ 0 ], values [ 1 ], format, parts };

	}

	for ( const mold_channel& one : in.channels )
		in.strides [ one.stream ] = stock::max ( in.strides [ one.stream ], one.parts == 0 ? 0 : ( one.offset + one.parts * molding_size ( one.format ) + 3 ) & ~3 );

	for ( int32_t i = 0; i < MOLDING_STREAMS; i++ ) {

		in.starts [ i ] = at;
		at = ( at + static_cast < int64_t > ( in.strides [ i ] ) * in.vertices + 15 ) & ~15ll;

	}

}

bool content::molding_reads ( const mold& in, int32_t channel, int32_t vertex, float ( &out ) [ 4 ] ) {

	const mold_channel& one = in.channels [ channel ];
	int32_t size = molding_size ( one.format );
	int64_t at = in.starts [ one.stream ] + static_cast < int64_t > ( in.strides [ one.stream ] ) * vertex + one.offset;

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = i == 3 ? 1.0f : 0.0f;

	if ( one.parts == 0 || at + one.parts * size > in.bytes.count ( ) )
		return false;

	for ( int32_t i = 0; i < one.parts; i++, at += size ) {

		const uint8_t* from = in.bytes.data ( ) + at;
		uint32_t raw = size == 1 ? from [ 0 ] : size == 2 ? stock::read_le16 ( from ) : stock::read_le32 ( from );
		float value = 0.0f;

		if ( one.format == 0 )
			stock::bytes_copy ( &value, &raw, 4 );
		else if ( one.format == 1 )
			value = stock::half_to_float ( static_cast < uint16_t > ( raw ) );
		else if ( one.format == 2 )
			value = static_cast < float > ( raw ) / 255.0f;
		else if ( one.format == 3 )
			value = stock::max ( static_cast < float > ( static_cast < int8_t > ( raw ) ) / 127.0f, -1.0f );
		else if ( one.format == 4 )
			value = static_cast < float > ( raw ) / 65535.0f;
		else if ( one.format == 5 )
			value = stock::max ( static_cast < float > ( static_cast < int16_t > ( raw ) ) / 32767.0f, -1.0f );
		else
			value = static_cast < float > ( raw );

		out [ i ] = stock::is_finite ( value ) ? value : 0.0f;

	}

	return true;

}

bool content::molding_pressed ( mold& in ) {

	stock::list < float > places;

	if ( !molding_floats ( in, "m_Vertices", places ) || places.count ( ) < 3 || places.count ( ) / 3 > MODEL_VERTICES_MOST || !molding_wholes ( in, "m_Triangles", in.indices ) )
		return false;

	in.vertices = places.count ( ) / 3;

	for ( int32_t i = 0; i < in.vertices; i++ ) {

		models::model_vertex& made = in.out.vertices.emplace ( );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = k == 0 ? -places [ i * 3 + k ] : places [ i * 3 + k ];

	}

	molding_pressed_normals ( in );
	molding_pressed_uvs ( in );

	stock::list < float > tints;

	if ( molding_floats ( in, "m_FloatColors", tints ) && tints.count ( ) == in.vertices * 4 )
		for ( int32_t i = 0; i < tints.count ( ); i++ )
			in.out.vertices [ in.out.vertices.count ( ) - in.vertices + i / 4 ].tint [ i % 4 ] = models::model_tint ( tints [ i ] );

	return true;

}

bool content::molding_floats ( const mold& in, const char* name, stock::list < float >& out ) {

	int32_t from = sheets_under ( in.held, in.root, "m_CompressedMesh", name );
	int64_t bits = sheets_whole ( in.held, sheets_child ( in.held, from, "m_BitSize" ), 0 );
	double range = sheets_real ( in.held, sheets_child ( in.held, from, "m_Range" ), 0.0 );
	double start = sheets_real ( in.held, sheets_child ( in.held, from, "m_Start" ), 0.0 );
	stock::list < uint32_t > wholes;

	out.clear ( );

	if ( !molding_wholes ( in, name, wholes ) )
		return false;

	double most = static_cast < double > ( ( 1ull << bits ) - 1ull );

	for ( uint32_t one : wholes )
		out.push ( static_cast < float > ( stock::is_finite ( range ) && stock::is_finite ( start ) ? start + static_cast < double > ( one ) / most * range : 0.0 ) );

	return true;

}

bool content::molding_wholes ( const mold& in, const char* name, stock::list < uint32_t >& out ) {

	int32_t from = sheets_under ( in.held, in.root, "m_CompressedMesh", name );
	int64_t count = sheets_whole ( in.held, sheets_child ( in.held, from, "m_NumItems" ), 0 );
	int64_t bits = sheets_whole ( in.held, sheets_child ( in.held, from, "m_BitSize" ), 0 );
	stock::list < uint8_t > bytes;

	out.clear ( );

	if ( count < 1 || bits < 1 || bits > 32 || !casting_bytes ( in.held, sheets_child ( in.held, from, "m_Data" ), bytes ) || count > static_cast < int64_t > ( bytes.count ( ) ) * 8 / bits )
		return false;

	out.reserve ( static_cast < int32_t > ( count ) );

	for ( int64_t i = 0, at = 0; i < count; i++ ) {

		uint32_t made = 0;

		for ( int32_t got = 0; got < bits; ) {

			int32_t inside = static_cast < int32_t > ( at & 7 );
			int32_t taken = stock::min ( static_cast < int32_t > ( bits ) - got, 8 - inside );

			made |= static_cast < uint32_t > ( ( bytes [ static_cast < int32_t > ( at >> 3 ) ] >> inside ) & ( ( 1 << taken ) - 1 ) ) << got;
			got += taken;
			at += taken;

		}

		out.push ( made );

	}

	return true;

}

void content::molding_pressed_normals ( mold& in ) {

	stock::list < float > flat;
	stock::list < uint32_t > signs;
	int32_t first = in.out.vertices.count ( ) - in.vertices;

	if ( !molding_floats ( in, "m_Normals", flat ) || !molding_wholes ( in, "m_NormalSigns", signs ) || flat.count ( ) != in.vertices * 2 || signs.count ( ) != in.vertices )
		return;

	for ( int32_t i = 0; i < in.vertices; i++ ) {

		float x = flat [ i * 2 ];
		float y = flat [ i * 2 + 1 ];
		float rest = 1.0f - x * x - y * y;
		float length = rest < 0.0f ? stock::sqrt ( x * x + y * y ) : 1.0f;
		float z = rest > 0.0f ? stock::sqrt ( rest ) : 0.0f;
		float* made = in.out.vertices [ first + i ].normal;

		made [ 0 ] = -x / length;
		made [ 1 ] = y / length;
		made [ 2 ] = signs [ i ] == 0 ? -z : z;

	}

	in.normals = true;

}

void content::molding_pressed_uvs ( mold& in ) {

	stock::list < float > flat;
	uint32_t told = static_cast < uint32_t > ( sheets_whole ( in.held, sheets_under ( in.held, in.root, "m_CompressedMesh", "m_UVInfo" ), 0 ) );
	int32_t first = in.out.vertices.count ( ) - in.vertices;
	int32_t parts = told == 0 ? 2 : static_cast < int32_t > ( told & 3u ) + 1;

	if ( ( told != 0 && ( told & MOLDING_UV_KNOWN ) == 0 ) || !molding_floats ( in, "m_UV", flat ) || flat.count ( ) / parts < in.vertices )
		return;

	for ( int32_t i = 0; i < in.vertices; i++ ) {

		in.out.vertices [ first + i ].uv [ 0 ] = flat [ i * parts ];
		in.out.vertices [ first + i ].uv [ 1 ] = 1.0f - ( parts > 1 ? flat [ i * parts + 1 ] : 0.0f );

	}

}

void content::molding_parts ( mold& in, guest_shape& shape ) {

	const int32_t three [ 3 ] = { 0, 2, 1 };
	const int32_t rest [ 3 ] = { 0, 3, 2 };
	int32_t list = sheets_child ( in.held, in.root, "m_SubMeshes" );
	int32_t step = sheets_whole ( in.held, sheets_child ( in.held, in.root, "m_IndexFormat" ), 0 ) != 0 ? 4 : 2;
	int32_t first = in.out.vertices.count ( ) - in.vertices;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.held.nodes [ list ].first; at >= 0; at = in.held.nodes [ at ].next ) {

		int64_t from = sheets_whole ( in.held, sheets_child ( in.held, at, "firstByte" ), 0 ) / step;
		int64_t count = sheets_whole ( in.held, sheets_child ( in.held, at, "indexCount" ), 0 );
		int64_t form = sheets_whole ( in.held, sheets_child ( in.held, at, "topology" ), 0 );
		int64_t base = sheets_whole ( in.held, sheets_child ( in.held, at, "baseVertex" ), 0 );
		int32_t corners = form == 0 ? 3 : form == 2 ? 4 : 0;
		models::model_part made;

		made.material = stock::writer ( ).add ( shape.name ).letter ( ' ' ).number ( shape.looks.count ( ) + 1 ).take ( );
		made.first_index = in.out.indices.count ( );
		made.node = in.node;
		shape.looks.push ( made.material );

		if ( corners == 0 || from < 0 || count < 0 || from > in.indices.count ( ) || count > in.indices.count ( ) - from )
			continue;

		for ( int64_t i = 0; i + corners <= count; i += corners ) {

			for ( int32_t half = 0; half < corners - 2; half++ ) {

				uint32_t picked [ 3 ];
				bool fine = true;

				molding_corner ( in, base, from + i, picked, half == 0 ? three : rest );

				for ( uint32_t one : picked )
					fine = fine && one < static_cast < uint32_t > ( in.vertices );

				for ( int32_t k = 0; k < 3 && fine; k++ )
					in.out.indices.push ( picked [ k ] + static_cast < uint32_t > ( first ) );

			}

		}

		made.index_count = in.out.indices.count ( ) - made.first_index;

		if ( made.index_count > 0 )
			in.out.parts.push ( made );

	}

}

void content::molding_corner ( mold& in, int64_t base, int64_t at, uint32_t ( &out ) [ 3 ], const int32_t ( &order ) [ 3 ] ) {

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = static_cast < uint32_t > ( stock::clamp ( static_cast < int64_t > ( in.indices [ static_cast < int32_t > ( at ) + order [ k ] ] ) + base, 0ll, 0xFFFFFFFFll ) );

}

void content::molding_shapes ( mold& in ) {

	const char* axes [ 3 ] = { "x", "y", "z" };
	int32_t all = sheets_child ( in.held, in.root, "m_Shapes" );
	int32_t points = sheets_child ( in.held, all, "vertices" );
	int32_t frames = sheets_child ( in.held, all, "shapes" );
	int32_t channels = sheets_child ( in.held, all, "channels" );
	stock::list < int32_t > rows;
	stock::list < int32_t > shots;
	int32_t target = 0;

	for ( int32_t at = points < 0 ? SHEETS_NONE : in.held.nodes [ points ].first; at >= 0; at = in.held.nodes [ at ].next )
		rows.push ( at );

	for ( int32_t at = frames < 0 ? SHEETS_NONE : in.held.nodes [ frames ].first; at >= 0; at = in.held.nodes [ at ].next )
		shots.push ( at );

	for ( int32_t at = channels < 0 ? SHEETS_NONE : in.held.nodes [ channels ].first; at >= 0 && target < MODEL_MORPHS_MOST; at = in.held.nodes [ at ].next ) {

		int64_t last = sheets_whole ( in.held, sheets_child ( in.held, at, "frameIndex" ), 0 ) + sheets_whole ( in.held, sheets_child ( in.held, at, "frameCount" ), 1 ) - 1;
		models::model_morph made;

		if ( last < 0 || last >= shots.count ( ) )
			continue;

		int64_t first = sheets_whole ( in.held, sheets_child ( in.held, shots [ static_cast < int32_t > ( last ) ], "firstVertex" ), 0 );
		int64_t count = sheets_whole ( in.held, sheets_child ( in.held, shots [ static_cast < int32_t > ( last ) ], "vertexCount" ), 0 );

		if ( first < 0 || count < 0 || first > rows.count ( ) || count > rows.count ( ) - first )
			continue;

		made.node = in.node;
		made.target = target++;
		made.first_vertex = in.out.vertices.count ( ) - in.vertices;
		made.bound = true;

		for ( int64_t i = first; i < first + count; i++ ) {

			int32_t row = rows [ static_cast < int32_t > ( i ) ];
			int64_t point = sheets_whole ( in.held, sheets_child ( in.held, row, "index" ), -1 );

			if ( point < 0 || point >= in.vertices )
				continue;

			made.points.push ( made.first_vertex + static_cast < int32_t > ( point ) );

			for ( int32_t k = 0; k < 3; k++ ) {

				float sign = k == 0 ? -1.0f : 1.0f;

				made.positions.push ( static_cast < float > ( sheets_real ( in.held, sheets_under ( in.held, row, "vertex", axes [ k ] ), 0.0 ) ) * sign );
				made.normals.push ( static_cast < float > ( sheets_real ( in.held, sheets_under ( in.held, row, "normal", axes [ k ] ), 0.0 ) ) * sign );

			}

		}

		made.count = made.points.count ( );
		in.out.nodes [ in.node ].morph_names.push ( sheets_text ( in.held, sheets_child ( in.held, at, "name" ) ) );
		in.out.nodes [ in.node ].weights.push ( 0.0f );
		in.out.morphs.push ( stock::move ( made ) );

	}

}

int32_t content::molding_size ( int32_t format ) {

	const int32_t sizes [ MOLDING_FORMATS ] = { 4, 2, 1, 1, 2, 2, 1, 1, 2, 2, 4, 4 };

	return sizes [ format ];

}