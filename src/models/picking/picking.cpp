#include "models/picking/picking.h"
#include "models/lands/plans/plans.h"
#include "models/loading/loading.h"
#include "models/outfits/joining/joining.h"
#include "models/trees/recipes/recipes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::picking_is ( const stock::text& path ) {

	return path.find ( "?" ) > 0 && !outfits_is ( path ) && !trees_is ( path ) && !lands_is ( path );

}

bool models::picking_load ( const stock::text& path, model& out, stock::text& why ) {

	model_pick pick;

	out = model ( );

	if ( !picking_read ( outfits_words ( path ), pick, why ) || !model_load ( outfits_bare ( path ), out, why ) )
		return false;

	return picking_apply ( pick, out, why );

}

bool models::picking_read ( const stock::text& words, model_pick& out, stock::text& why ) {

	int32_t from = 0;

	while ( from < words.size ( ) ) {

		int32_t end = words.find ( "&", from );
		int32_t size = ( end < 0 ? words.size ( ) : end ) - from;
		stock::text one = words.part ( from, size );
		int32_t mark = one.find ( "=" );
		stock::text kind = mark < 0 ? one : one.part ( 0, mark );

		from += size + 1;

		if ( one.empty ( ) )
			continue;

		if ( mark < 0 || ( !( kind == PICKING_MESH ) && !( kind == PICKING_MATERIAL ) ) ) {

			why = stock::writer ( ).add ( "after a model's name comes ?mesh= or ?material= and a name, not " ).add ( one ).take ( );

			return false;

		}

		stock::list < stock::text >& to = kind == PICKING_MESH ? out.meshes : out.materials;

		if ( to.count ( ) >= PICKING_NAMES_MOST ) {

			why = stock::writer ( ).add ( "a model's path names at most " ).number ( PICKING_NAMES_MOST ).add ( " meshes and as many materials" ).take ( );

			return false;

		}

		to.push ( picking_plain ( one.part ( mark + 1, one.size ( ) - mark - 1 ) ) );

	}

	return true;

}

stock::text models::picking_plain ( const stock::text& name ) {

	stock::writer out;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		int32_t value = 0;
		bool coded = name [ i ] == '%' && i + 2 < name.size ( );

		for ( int32_t k = 1; coded && k < 3; k++ ) {

			char letter = name [ i + k ];
			int32_t digit = letter >= '0' && letter <= '9' ? letter - '0' : letter >= 'a' && letter <= 'f' ? letter - 'a' + 10 : letter >= 'A' && letter <= 'F' ? letter - 'A' + 10 : -1;

			coded = digit >= 0;
			value = value * 16 + digit;

		}

		out.letter ( coded ? static_cast < char > ( value ) : name [ i ] );
		i += coded ? 2 : 0;

	}

	return out.take ( );

}

void models::picking_put ( stock::text& into, const char* kind, const stock::text& name ) {

	const char* digits = "0123456789abcdef";
	stock::writer out;

	out.add ( into ).letter ( into.find ( "?" ) < 0 ? '?' : '&' ).add ( kind ).letter ( '=' );

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		uint8_t letter = static_cast < uint8_t > ( name [ i ] );
		bool plain = letter >= 32 && letter != 127 && letter != '%' && letter != '&' && letter != '=' && letter != '?' && letter != '#' && letter != '"' && letter != '\\';

		if ( plain )
			out.letter ( name [ i ] );
		else
			out.letter ( '%' ).letter ( digits [ letter >> 4 ] ).letter ( digits [ letter & 15 ] );

	}

	into = out.take ( );

}

stock::text models::picking_write ( const stock::text& path, const model_pick& pick ) {

	stock::text made = path;

	for ( const stock::text& one : pick.meshes )
		picking_put ( made, PICKING_MESH, one );

	for ( const stock::text& one : pick.materials )
		picking_put ( made, PICKING_MATERIAL, one );

	return made;

}

const stock::text& models::picking_node ( const model& of, const model_part& part ) {

	return part.node >= 0 && part.node < of.nodes.count ( ) ? of.nodes [ part.node ].name : of.remark;

}

bool models::picking_apply ( const model_pick& pick, model& made, stock::text& why ) {

	const stock::list < stock::text >* asked [ 2 ] = { &pick.meshes, &pick.materials };
	const char* kinds [ 2 ] = { "mesh", "material" };
	stock::list < model_part > kept;

	for ( int32_t k = 0; k < 2; k++ ) {

		for ( const stock::text& name : *asked [ k ] ) {

			bool there = false;

			for ( const model_part& part : made.parts )
				there = there || ( k == 0 ? part.node >= 0 && picking_node ( made, part ) == name : part.material == name );

			if ( there )
				continue;

			why = stock::writer ( ).add ( "the model has no " ).add ( kinds [ k ] ).add ( " called " ).add ( name ).take ( );
			made = model ( );

			return false;

		}

	}

	for ( model_part& part : made.parts ) {

		bool wanted = pick.meshes.empty ( ) || ( part.node >= 0 && pick.meshes.find ( picking_node ( made, part ) ) >= 0 );

		if ( wanted && ( pick.materials.empty ( ) || pick.materials.find ( part.material ) >= 0 ) ) {

			part.level_count = 0;
			kept.push ( stock::move ( part ) );

		}

	}

	if ( kept.empty ( ) ) {

		why = stock::text ( "no part of the model has both that mesh and that material" );
		made = model ( );

		return false;

	}

	made.parts = stock::move ( kept );
	made.sways.clear ( );
	made.pieces.clear ( );
	outfits_tidy ( made );
	model_bounds ( made );

	return true;

}

bool models::picking_rests_on ( const stock::text& full, const stock::text& changed ) {

	return picking_is ( full ) && outfits_bare ( full ) == changed;

}