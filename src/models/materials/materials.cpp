#include "models/materials/materials.h"
#include "content/packs/mounting/mounting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const models::material_field models::material_fields [ MATERIAL_FIELDS ] = {

	{ "color", material_kind::COLOR, __builtin_offsetof ( material, color ), 4, 0.0f, 1.0f, "Multiplies the picture, and each mesh's own color" },
	{ "picture", material_kind::PICTURE, 0, 1, 0.0f, 0.0f, "The surface's color" },
	{ "metal", material_kind::NUMBER, __builtin_offsetof ( material, metal ), 1, 0.0f, 1.0f, "0 for paint, wood or stone, 1 for bare metal" },
	{ "rough", material_kind::NUMBER, __builtin_offsetof ( material, rough ), 1, 0.0f, 1.0f, "0 for a mirror finish, 1 for chalk" },
	{ "finish", material_kind::PICTURE, 2, 1, 0.0f, 0.0f, "Its green multiplies rough and its blue multiplies metal" },
	{ "bumps", material_kind::PICTURE, 1, 1, 0.0f, 0.0f, "A normal map, with green pointing up" },
	{ "bump_scale", material_kind::NUMBER, __builtin_offsetof ( material, bump_scale ), 1, -16.0f, 16.0f, "How deep the bumps look; below 0 turns them inside out" },
	{ "glow", material_kind::COLOR, __builtin_offsetof ( material, glow ), 4, 0.0f, 1.0f, "Light the surface gives off on its own" },
	{ "glow_strength", material_kind::NUMBER, __builtin_offsetof ( material, glow_strength ), 1, 0.0f, 10000.0f, "Multiplies the glow; above 1 it can bloom" },
	{ "glow_picture", material_kind::PICTURE, 3, 1, 0.0f, 0.0f, "Where it glows, and in what color" },
	{ "shade", material_kind::PICTURE, 4, 1, 0.0f, 0.0f, "How open each place is to light from all around, in its red" },
	{ "shade_strength", material_kind::NUMBER, __builtin_offsetof ( material, shade_strength ), 1, 0.0f, 1.0f, "How much the shade picture darkens" },
	{ "tiling", material_kind::NUMBER, __builtin_offsetof ( material, tiling ), 2, -10000.0f, 10000.0f, "How many times the pictures repeat across and down" },
	{ "offset", material_kind::NUMBER, __builtin_offsetof ( material, offset ), 2, -10000.0f, 10000.0f, "Slides the pictures; 1 is a whole picture" },
	{ "cutout", material_kind::NUMBER, __builtin_offsetof ( material, cutout ), 1, 0.0f, 1.0f, "Parts less opaque than this are cut away" },
	{ "blend", material_kind::CHOICE, __builtin_offsetof ( material, blend ), 1, 0.0f, 0.0f, "Solid, see-through by its opacity, or added over what is behind", { "solid", "see_through", "add" } },
	{ "sides", material_kind::CHOICE, __builtin_offsetof ( material, sides ), 1, 0.0f, 0.0f, "Which sides of a see-through or added surface show; a solid one shows both", { "front", "both" } },
	{ "coat", material_kind::NUMBER, __builtin_offsetof ( material, coat ), 1, 0.0f, 1.0f, "A clear, smooth layer on top, as on car paint or lacquered wood" },
	{ "coat_rough", material_kind::NUMBER, __builtin_offsetof ( material, coat_rough ), 1, 0.0f, 1.0f, "How dull the clear layer is" },
	{ "cloth", material_kind::COLOR, __builtin_offsetof ( material, cloth ), 4, 0.0f, 1.0f, "The color of the soft shine at the edges of fabric, dust or felt; black has none" },
	{ "cloth_rough", material_kind::NUMBER, __builtin_offsetof ( material, cloth_rough ), 1, 0.0f, 1.0f, "Low keeps the shine at the edges, high spreads it over the fabric" },
	{ "through", material_kind::COLOR, __builtin_offsetof ( material, through ), 4, 0.0f, 1.0f, "How much light passes through a thin sheet such as a leaf, paper or a curtain" },
	{ "soft", material_kind::COLOR, __builtin_offsetof ( material, soft ), 4, 0.0f, 1.0f, "How far light spreads around under the surface of skin, wax or marble, for each color" },
	{ "soft_depth", material_kind::NUMBER, __builtin_offsetof ( material, soft_depth ), 1, 0.0f, 10.0f, "How many meters of the body light passes before little is left" },
	{ "soft_spread", material_kind::NUMBER, __builtin_offsetof ( material, soft_spread ), 1, 0.0f, 1.0f, "How many meters light spreads sideways under the surface, softening the edges of light and shadow in the color of soft" },
	{ "stretch", material_kind::NUMBER, __builtin_offsetof ( material, stretch ), 1, -1.0f, 1.0f, "Draws highlights out along the surface for brushed metal or hair, below 0 across it" },
	{ "stretch_turn", material_kind::NUMBER, __builtin_offsetof ( material, stretch_turn ), 1, -1.0f, 1.0f, "Turns that direction, and the way strands of hair run; 1 is a full turn" },
	{ "hair", material_kind::NUMBER, __builtin_offsetof ( material, hair ), 1, 0.0f, 1.0f, "Answers light as strands of hair or fur that run down the picture, with a clear shine, a colored one and light that comes through" },
	{ "hair_lift", material_kind::NUMBER, __builtin_offsetof ( material, hair_lift ), 1, 0.0f, 10.0f, "How many degrees the scales of a strand stand off it, moving the clear shine toward the tip and the colored one toward the root" },
	{ "iris", material_kind::NUMBER, __builtin_offsetof ( material, iris ), 1, 0.0f, 0.5f, "The radius of an eye's iris in the middle of the picture, 0.5 for the whole picture; it lies behind clear fluid that bends the view of it" },
	{ "iris_deep", material_kind::NUMBER, __builtin_offsetof ( material, iris_deep ), 1, 0.0f, 2.0f, "How deep the iris lies behind the front of the eye, in its own radii" },
	{ "layer1", material_kind::LAYER, 0, 1, 0.0f, 0.0f, "A material that shows where the layers' picture is red" },
	{ "layer2", material_kind::LAYER, 1, 1, 0.0f, 0.0f, "A material that shows where the layers' picture is green" },
	{ "layer3", material_kind::LAYER, 2, 1, 0.0f, 0.0f, "A material that shows where the layers' picture is blue" },
	{ "layers", material_kind::PICTURE, MATERIAL_MASK, 1, 0.0f, 0.0f, "Where each layer covers the ones below, over the whole surface" },
	{ "layer_edge", material_kind::NUMBER, __builtin_offsetof ( material, layer_edge ), 1, 0.0f, 1.0f, "0 fades between layers as the picture does, 1 cuts sharply" },
	{ "glass", material_kind::NUMBER, __builtin_offsetof ( material, glass ), 1, 0.0f, 1.0f, "How much light passes, bent, through glass, water or ice, tinted by the color" },
	{ "bend", material_kind::NUMBER, __builtin_offsetof ( material, bend ), 1, 1.0f, 3.0f, "How strongly it bends light: 1.33 for water, 1.5 for glass, 2.4 for diamond" },
	{ "thick", material_kind::NUMBER, __builtin_offsetof ( material, thick ), 1, 0.0f, 100.0f, "How many meters light travels inside; more moves what is behind further" },
	{ "sway", material_kind::NUMBER, __builtin_offsetof ( material, sway ), 1, 0.0f, 100.0f, "How many meters the top leans in a wind of strength 1" },
	{ "flutter", material_kind::NUMBER, __builtin_offsetof ( material, flutter ), 1, 0.0f, 10.0f, "How many meters leaves shake in the same wind" },
	{ "edges", material_kind::CHOICE, __builtin_offsetof ( material, edges ), 1, 0.0f, 0.0f, "What shows past the edge of a picture: it again, or its last pixels, as cut-out grass and leaves want", { "repeat", "clamp" } },
	{ "packing", material_kind::CHOICE, __builtin_offsetof ( material, packing ), 1, 0.0f, 0.0f, "How its pictures are kept in the graphics card's memory: fine at a quarter of their size, small at an eighth when nothing in them is clear, or plain as they are", { "small", "fine", "plain" } },
	{ "cover", material_kind::PICTURE, MATERIAL_COVER, 1, 0.0f, 0.0f, "Where it may be painted on an item, in its red" },
	{ "worn", material_kind::PICTURE, MATERIAL_WORN, 1, 0.0f, 0.0f, "Where the paint wears off first, white before black; without one it wears in specks" },
	{ "worn_edge", material_kind::NUMBER, __builtin_offsetof ( material, worn_edge ), 1, 0.0f, 1.0f, "0 chips off with a sharp edge, 1 fades away" },
	{ "vary_size", material_kind::NUMBER, __builtin_offsetof ( material, vary_size ), 1, 0.0f, 0.9f, "How much the seed may grow or shrink the picture; 0.5 is by half" },
	{ "vary_turn", material_kind::NUMBER, __builtin_offsetof ( material, vary_turn ), 1, 0.0f, 180.0f, "How many degrees the seed may turn the picture either way" },
	{ "vary_place", material_kind::NUMBER, __builtin_offsetof ( material, vary_place ), 1, 0.0f, 1.0f, "How far the seed may slide the picture; 1 is anywhere" },
	{ "shading", material_kind::SHADING, 0, 1, 0.0f, 0.0f, "A .shade file whose respond function says how it answers each light; empty is the engine's own" },
	{ "moving", material_kind::SHADING, 1, 1, 0.0f, 0.0f, "A .shade file whose move function says where each point of a model goes; empty leaves them in place" },
	{ "moving_reach", material_kind::NUMBER, __builtin_offsetof ( material, moving_reach ), 1, 0.0f, 100.0f, "How many meters the code moves a point at most, for the shadows" },
	{ "flat_picture", material_kind::CHOICE, __builtin_offsetof ( material, flat_picture ), 1, 0.0f, 0.0f, "The picture a 2D entity that has one of its own shows: its own, or this material's", { "own", "material" } }

};

bool models::material_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( path ).get ( ), &MATERIAL_ENDING [ 1 ] );

}

bool models::material_names_file ( material_kind kind ) {

	return kind == material_kind::PICTURE || kind == material_kind::LAYER || kind == material_kind::SHADING;

}

bool models::material_special ( const material& of ) {

	const char* parts [ 8 ] = { "coat", "cloth", "through", "soft", "stretch", "glass", "hair", "iris" };

	for ( const char* part : parts )
		if ( material_link_find ( of, stock::text ( part ) ) )
			return true;

	return of.coat > 0.0f || of.glass > 0.0f || of.hair > 0.0f || of.iris > 0.0f || of.stretch != 0.0f || of.cloth [ 0 ] + of.cloth [ 1 ] + of.cloth [ 2 ] + of.through [ 0 ] + of.through [ 1 ] + of.through [ 2 ] + of.soft [ 0 ] + of.soft [ 1 ] + of.soft [ 2 ] > 0.0f;

}

bool models::material_spreads ( const material& of ) {

	if ( !material_solid ( of ) || !of.shading.empty ( ) )
		return false;

	for ( const material& layer : of.over )
		if ( material_spreads ( layer ) )
			return true;

	return of.soft_spread > 0.0f || material_link_find ( of, stock::text ( "soft_spread" ) );

}

bool models::material_glass ( const material& of ) {

	for ( const material& layer : of.over )
		if ( material_glass ( layer ) )
			return true;

	return of.glass > 0.0f || material_link_find ( of, stock::text ( "glass" ) );

}

bool models::material_solid ( const material& of ) {

	return of.blend == material_blend::SOLID && !material_glass ( of );

}

int32_t models::material_field_find ( const char* name ) {

	stock::text wanted ( name );

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( wanted == material_fields [ i ].name )
			return i;

	return -1;

}

bool models::material_linked ( const material& of ) {

	for ( const material& layer : of.over )
		if ( !layer.links.empty ( ) )
			return true;

	return !of.links.empty ( );

}

stock::text& models::material_path ( material& of, const material_field& field ) {

	return field.kind == material_kind::SHADING ? ( field.offset ? of.moving : of.shading ) : field.kind == material_kind::LAYER ? of.layers [ field.offset ] : of.pictures [ field.offset ];

}

const stock::text& models::material_path ( const material& of, const material_field& field ) {

	return field.kind == material_kind::SHADING ? ( field.offset ? of.moving : of.shading ) : field.kind == material_kind::LAYER ? of.layers [ field.offset ] : of.pictures [ field.offset ];

}

bool models::material_layered ( const material& of ) {

	return !of.layers [ 0 ].empty ( ) || !of.layers [ 1 ].empty ( ) || !of.layers [ 2 ].empty ( );

}

bool models::material_field_read ( const stock::lines_document& read, int32_t line, int32_t field, material& out ) {

	const material_field& known = material_fields [ field ];

	bool counted = known.kind == material_kind::NUMBER || known.kind == material_kind::COLOR;
	int32_t tokens = counted ? material_link_read ( read, line, out ) : stock::lines_tokens ( read, line );

	if ( tokens != known.count + 1 )
		return false;

	if ( known.kind == material_kind::CHOICE ) {

		for ( int32_t i = 0; i < MATERIAL_CHOICES && known.choices [ i ]; i++ ) {

			if ( !stock::lines_word_is ( read, line, 1, known.choices [ i ] ) )
				continue;

			stock::bytes_copy ( reinterpret_cast < uint8_t* > ( &out ) + known.offset, &i, 4 );
			out.set |= 1ull << field;

			return true;

		}

		return false;

	}

	if ( material_names_file ( known.kind ) ) {

		const stock::lines_token* named = stock::lines_token_at ( read, line, 1 );

		if ( named->kind != stock::lines_kind::TEXT )
			return false;

		material_path ( out, known ) = stock::text ( stock::lines_letters ( read, named ), named->text_size );
		out.set |= 1ull << field;

		return true;

	}

	float* into = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &out ) + known.offset );

	for ( int32_t i = 0; i < known.count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( read, line, i + 1 );

		if ( one->kind != stock::lines_kind::NUMBER || stock::is_nan ( one->number ) )
			return false;

		into [ i ] = stock::clamp ( static_cast < float > ( one->number ), known.least, known.most );

	}

	out.set |= 1ull << field;

	return true;

}

void models::material_field_write ( const material& from, int32_t field, stock::lines_writer& out ) {

	const material_field& known = material_fields [ field ];
	const uint8_t* at = reinterpret_cast < const uint8_t* > ( &from ) + known.offset;

	stock::lines_word ( out, known.name );

	if ( known.kind == material_kind::CHOICE )
		stock::lines_word ( out, known.choices [ *reinterpret_cast < const int32_t* > ( at ) ] );
	else if ( material_names_file ( known.kind ) )
		stock::lines_text ( out, material_path ( from, known ).get ( ), material_path ( from, known ).size ( ) );
	else
		for ( int32_t i = 0; i < known.count; i++ )
			stock::lines_number ( out, reinterpret_cast < const float* > ( at ) [ i ] );

	material_link_write ( from, stock::text ( known.name ), out );
	stock::lines_end ( out );

}

void models::material_field_copy ( const material& from, int32_t field, material& into ) {

	const material_field& known = material_fields [ field ];

	if ( material_names_file ( known.kind ) )
		material_path ( into, known ) = material_path ( from, known );
	else
		stock::bytes_copy ( reinterpret_cast < uint8_t* > ( &into ) + known.offset, reinterpret_cast < const uint8_t* > ( &from ) + known.offset, known.count * 4 );

}

const models::material_link* models::material_link_find ( const material& from, const stock::text& part ) {

	for ( const material_link& one : from.links )
		if ( one.part == part )
			return &one;

	return nullptr;

}

void models::material_link_put ( material& into, const stock::text& part, const stock::text& value ) {

	for ( int32_t i = into.links.count ( ) - 1; i >= 0; i-- )
		if ( into.links [ i ].part == part )
			into.links.remove ( i );

	if ( !value.empty ( ) )
		into.links.push ( material_link { part, value } );

}

int32_t models::material_link_read ( const stock::lines_document& read, int32_t line, material& out ) {

	int32_t tokens = stock::lines_tokens ( read, line );
	int32_t part = stock::lines_word_is ( read, line, 0, "set" ) ? 1 : 0;

	if ( tokens < 4 + part || !stock::lines_word_is ( read, line, tokens - 2, "shared" ) )
		return tokens;

	const stock::lines_token* name = stock::lines_token_at ( read, line, part );
	const stock::lines_token* value = stock::lines_token_at ( read, line, tokens - 1 );

	if ( name->kind != stock::lines_kind::WORD || value->kind != stock::lines_kind::WORD )
		return tokens;

	material_link_put ( out, stock::text ( stock::lines_letters ( read, name ), name->text_size ), stock::text ( stock::lines_letters ( read, value ), value->text_size ) );

	return tokens - 2;

}

void models::material_link_write ( const material& from, const stock::text& part, stock::lines_writer& out ) {

	const material_link* link = material_link_find ( from, part );

	if ( !link )
		return;

	stock::lines_word ( out, "shared" );
	stock::lines_word ( out, link->value.get ( ) );

}

void models::material_share ( material& into, const material_shared* shared, int32_t count ) {

	for ( const material_link& link : into.links ) {

		stock::name name ( link.value );
		int32_t field = material_field_find ( link.part.get ( ) );

		for ( int32_t i = 0; i < count; i++ ) {

			if ( !( shared [ i ].name == name ) )
				continue;

			if ( field >= 0 ) {

				const material_field& known = material_fields [ field ];
				float* at = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &into ) + known.offset );

				for ( int32_t c = 0; c < known.count; c++ )
					at [ c ] = stock::clamp ( shared [ i ].values [ c ], known.least, known.most );

				continue;

			}

			for ( material_knob& knob : into.knobs )
				if ( knob.name == link.part )
					stock::bytes_copy ( knob.values, shared [ i ].values, 16 );

		}

	}

	for ( material& layer : into.over )
		material_share ( layer, shared, count );

}

const models::material_knob* models::material_knob_find ( const material& from, const stock::text& name ) {

	for ( const material_knob& one : from.knobs )
		if ( one.name == name )
			return &one;

	return nullptr;

}

void models::material_knob_put ( material& into, const material_knob& one ) {

	for ( material_knob& held : into.knobs ) {

		if ( !( held.name == one.name ) )
			continue;

		held = one;

		return;

	}

	into.knobs.push ( one );

}

bool models::material_knob_read ( const stock::lines_document& read, int32_t line, material& out ) {

	const stock::lines_token* name = stock::lines_token_at ( read, line, 1 );
	const stock::lines_token* first = stock::lines_token_at ( read, line, 2 );
	int32_t count = material_link_read ( read, line, out ) - 2;
	material_knob made;

	if ( !name || !first || name->kind != stock::lines_kind::WORD || count > 4 || out.knobs.count ( ) >= MATERIAL_KNOBS_MOST )
		return false;

	made.name = stock::text ( stock::lines_letters ( read, name ), name->text_size );

	if ( first->kind == stock::lines_kind::TEXT ) {

		made.picture = stock::text ( stock::lines_letters ( read, first ), first->text_size );
		material_knob_put ( out, made );

		return count == 1;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( read, line, i + 2 );

		if ( one->kind != stock::lines_kind::NUMBER || stock::is_nan ( one->number ) )
			return false;

		made.values [ i ] = static_cast < float > ( one->number );

	}

	made.count = count;
	material_knob_put ( out, made );

	return true;

}

void models::material_knob_write ( const material& look, const material_knob& from, stock::lines_writer& out ) {

	stock::lines_word ( out, "set" );
	stock::lines_word ( out, from.name.get ( ) );

	if ( from.count == 0 )
		stock::lines_text ( out, from.picture.get ( ), from.picture.size ( ) );

	for ( int32_t i = 0; i < from.count; i++ )
		stock::lines_number ( out, from.values [ i ] );

	material_link_write ( look, from.name, out );
	stock::lines_end ( out );

}

bool models::material_parse ( const char* letters, int32_t size, material& out, stock::text& why ) {

	stock::lines_document read;

	out = material ( );

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).get ( ) );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( read, 0, 2 );

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "material" ) || !version || version->integer != 1 ) {

		why = stock::text ( "it does not start with lathe material 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* first = stock::lines_token_at ( read, line, 0 );
		const stock::lines_token* second = stock::lines_token_at ( read, line, 1 );
		stock::text word ( stock::lines_letters ( read, first ), first->text_size );
		int32_t field = material_field_find ( word.get ( ) );
		bool named = word == "from" || word == "code";

		if ( named && second && second->kind == stock::lines_kind::TEXT ) {

			( word == "from" ? out.from : out.code ) = stock::text ( stock::lines_letters ( read, second ), second->text_size );

			continue;

		}

		if ( field >= 0 ? material_field_read ( read, line, field, out ) : word == "set" && material_knob_read ( read, line, out ) )
			continue;

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( ": " ).add ( word ).add ( field >= 0 || named || word == "set" ? " has the wrong values" : " is not part of a material" ).get ( ) );

		return false;

	}

	return true;

}

stock::text models::material_text ( const material& from ) {

	stock::lines_writer out;

	out.out.add ( "lathe material 1\n" );

	if ( !from.from.empty ( ) ) {

		stock::lines_word ( out, "from" );
		stock::lines_text ( out, from.from.get ( ), from.from.size ( ) );
		stock::lines_end ( out );

	}

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( from.set & 1ull << i )
			material_field_write ( from, i, out );

	if ( !from.code.empty ( ) ) {

		stock::lines_word ( out, "code" );
		stock::lines_text ( out, from.code.get ( ), from.code.size ( ) );
		stock::lines_end ( out );

	}

	for ( const material_knob& one : from.knobs )
		material_knob_write ( from, one, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool models::material_load ( const stock::text& root, const stock::text& path, material& out, stock::list < stock::text >& files, stock::text& why ) {

	if ( !material_inherit ( root, path, out, files, why ) )
		return false;

	return material_layers_load ( root, out, files, why );

}

bool models::material_layers_load ( const stock::text& root, material& out, stock::list < stock::text >& files, stock::text& why ) {

	out.over.clear ( );

	for ( const stock::text& layer : out.layers ) {

		stock::list < stock::text > chain;
		material read;
		bool fine = layer.empty ( ) || material_inherit ( root, layer, read, chain, why );

		for ( const stock::text& file : chain )
			if ( files.find ( file ) < 0 )
				files.push ( file );

		if ( !fine )
			return false;

		out.over.push ( stock::move ( read ) );

	}

	return true;

}

bool models::material_inherit ( const stock::text& root, const stock::text& path, material& out, stock::list < stock::text >& chain, stock::text& why ) {

	stock::text file = stock::path_under ( root, path );
	stock::list < uint8_t > bytes;
	material parent;

	if ( chain.find ( file ) >= 0 || chain.count ( ) >= MATERIAL_PARENTS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( chain.find ( file ) >= 0 ? " is made from itself" : " has too many materials above it" ).get ( ) );

		return false;

	}

	chain.push ( file );

	if ( !content::mounting_fetch ( file, "a material", MATERIAL_BYTES_MOST, bytes, why, path.get ( ) ) )
		return false;

	if ( !material_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why ) ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( ", " ).add ( why ).get ( ) );

		return false;

	}

	if ( out.from.empty ( ) )
		return true;

	if ( !material_inherit ( root, out.from, parent, chain, why ) )
		return false;

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( !( out.set & 1ull << i ) )
			material_field_copy ( parent, i, out );

	if ( out.code.empty ( ) )
		out.code = parent.code;

	for ( const material_link& one : parent.links ) {

		int32_t field = material_field_find ( one.part.get ( ) );

		if ( field >= 0 ? !( out.set & 1ull << field ) : !material_knob_find ( out, one.part ) )
			out.links.push ( one );

	}

	for ( const material_knob& one : parent.knobs )
		if ( !material_knob_find ( out, one.name ) )
			out.knobs.push ( one );

	return true;

}