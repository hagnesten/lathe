#include "animation/skeletal/anatomy/anatomy.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

int32_t animation::anatomy_part ( int32_t side, int32_t part ) {

	return ANATOMY_SIDES + side * ANATOMY_SIDE_PARTS + part;

}

stock::text animation::anatomy_part_name ( int32_t part ) {

	const char* trunk [ ANATOMY_SIDES ] = { "hips", "neck", "head" };
	const char* limbs [ ANATOMY_FINGERS ] = { "shoulder", "arm", "forearm", "hand", "thigh", "shin", "foot", "toe" };
	const char* fingers [ 5 ] = { "thumb", "index", "middle", "ring", "little" };

	if ( part < ANATOMY_SIDES )
		return stock::text ( trunk [ part ] );

	int32_t side = ( part - ANATOMY_SIDES ) / ANATOMY_SIDE_PARTS;
	int32_t held = ( part - ANATOMY_SIDES ) % ANATOMY_SIDE_PARTS;
	stock::writer out;

	out.add ( side == 0 ? "left " : "right " );

	if ( held < ANATOMY_FINGERS )
		return out.add ( limbs [ held ] ).take ( );

	held -= ANATOMY_FINGERS;

	return out.add ( fingers [ held / ANATOMY_FINGER_JOINTS ] ).letter ( ' ' ).number ( held % ANATOMY_FINGER_JOINTS + 1 ).take ( );

}

int32_t animation::anatomy_part_find ( const char* name ) {

	for ( int32_t p = 0; name && p < ANATOMY_PARTS; p++ )
		if ( anatomy_part_name ( p ) == name )
			return p;

	return -1;

}

int32_t animation::anatomy_word_end ( const stock::text& name, int32_t at ) {

	char first = name [ at ];
	int32_t end = at + 1;

	if ( stock::lower ( first ) < 'a' || stock::lower ( first ) > 'z' )
		return end;

	bool capitals = first != stock::lower ( first ) && end < name.size ( ) && name [ end ] >= 'A' && name [ end ] <= 'Z';

	while ( end < name.size ( ) && ( capitals ? name [ end ] >= 'A' && name [ end ] <= 'Z' : name [ end ] >= 'a' && name [ end ] <= 'z' ) )
		end++;

	return end;

}

stock::text animation::anatomy_across ( const stock::text& name ) {

	const char* sides [ 4 ] = { "left", "right", "l", "r" };
	stock::writer out;
	int32_t end = 0;

	for ( int32_t at = 0; at < name.size ( ); at = end ) {

		end = anatomy_word_end ( name, at );

		stock::text word = name.part ( at, end - at );
		const char* turned = nullptr;

		for ( int32_t s = 0; s < 4 && !turned; s++ )
			if ( stock::equal_folded ( word.get ( ), sides [ s ] ) )
				turned = sides [ s ^ 1 ];

		if ( !turned ) {

			out.add ( word );

			continue;

		}

		bool first = word [ 0 ] != stock::lower ( word [ 0 ] );
		bool rest = word.size ( ) > 1 && word [ 1 ] != stock::lower ( word [ 1 ] );

		for ( int32_t i = 0; turned [ i ]; i++ )
			out.letter ( ( i == 0 ? first : rest ) ? stock::upper ( turned [ i ] ) : turned [ i ] );

	}

	return out.take ( );

}

animation::anatomy_name animation::anatomy_name_read ( const stock::text& name ) {

	anatomy_name out;
	stock::writer plain;
	stock::text word;
	int32_t at = name.find_last ( ':' ) + 1;

	while ( at < name.size ( ) ) {

		char first = stock::lower ( name [ at ] );
		int32_t end = anatomy_word_end ( name, at );

		if ( first < 'a' || first > 'z' ) {

			if ( first >= '0' && first <= '9' )
				plain.letter ( first );

			at = end;

			continue;

		}

		stock::writer lowered;

		for ( int32_t i = at; i < end; i++ )
			lowered.letter ( stock::lower ( name [ i ] ) );

		word = lowered.take ( );
		at = end;

		if ( word == "l" || word.starts ( "left" ) ) {

			out.side = 1;
			word = word.size ( ) > 4 ? word.part ( 4, word.size ( ) - 4 ) : stock::text ( );

		} else if ( word == "r" || word.starts ( "right" ) ) {

			out.side = 2;
			word = word.size ( ) > 5 ? word.part ( 5, word.size ( ) - 5 ) : stock::text ( );

		}

		out.helper = out.helper || word == "end" || word == "nub" || word == "ik" || word == "pole" || word == "target" || word == "twist" || word == "roll" || word == "metacarpal";
		plain.add ( word );

	}

	out.plain = plain.take ( );

	return out;

}

int32_t animation::anatomy_guess ( const anatomy_name& name, const anatomy& so_far ) {

	auto says = [ & ] ( const char* part ) { return name.plain.find ( part ) >= 0; };

	if ( name.helper )
		return -1;

	if ( name.side == 0 )
		return says ( "hip" ) || says ( "pelvis" ) ? ANATOMY_HIPS : says ( "neck" ) ? ANATOMY_NECK : says ( "head" ) ? ANATOMY_HEAD : -1;

	const char* fingers [ 5 ] = { "thumb", "index", "middle", "ring", "little" };
	int32_t side = name.side - 1;

	for ( int32_t f = 0; f < 5; f++ ) {

		if ( !says ( fingers [ f ] ) && !( f == 4 && says ( "pinky" ) ) )
			continue;

		for ( int32_t j = 0; j < ANATOMY_FINGER_JOINTS; j++ ) {

			int32_t part = anatomy_part ( side, ANATOMY_FINGERS + f * ANATOMY_FINGER_JOINTS + j );

			if ( so_far.parts [ part ] < 0 )
				return part;

		}

		return -1;

	}

	if ( says ( "toe" ) || says ( "ball" ) )
		return anatomy_part ( side, ANATOMY_TOE );

	if ( says ( "foot" ) || says ( "ankle" ) )
		return anatomy_part ( side, ANATOMY_FOOT );

	if ( says ( "thigh" ) || says ( "upperleg" ) || says ( "upleg" ) || says ( "hip" ) )
		return anatomy_part ( side, ANATOMY_THIGH );

	if ( says ( "shin" ) || says ( "calf" ) || says ( "knee" ) || says ( "leg" ) )
		return anatomy_part ( side, ANATOMY_SHIN );

	if ( says ( "forearm" ) || says ( "lowerarm" ) || says ( "elbow" ) )
		return anatomy_part ( side, ANATOMY_FOREARM );

	if ( says ( "hand" ) || says ( "wrist" ) )
		return anatomy_part ( side, ANATOMY_HAND );

	if ( says ( "shoulder" ) || says ( "clavicle" ) || says ( "collar" ) )
		return anatomy_part ( side, ANATOMY_SHOULDER );

	return says ( "arm" ) ? anatomy_part ( side, ANATOMY_ARM ) : -1;

}

void animation::anatomy_make ( const skeleton& bones, anatomy& out ) {

	out = anatomy ( );

	for ( int32_t& part : out.parts )
		part = -1;

	for ( int32_t joint : bones.order ) {

		int32_t part = anatomy_guess ( anatomy_name_read ( bones.joints [ joint ].name ), out );

		if ( part >= 0 && out.parts [ part ] < 0 )
			out.parts [ part ] = joint;

	}

	anatomy_finish ( bones, out );

}

void animation::anatomy_pair ( const skeleton& bones, anatomy& of ) {

	int32_t count = bones.joints.count ( );
	stock::list < anatomy_name > names;
	stock::list < int32_t > across;

	for ( const skeleton_joint& joint : bones.joints ) {

		names.push ( anatomy_name_read ( joint.name ) );
		across.push ( -1 );

	}

	for ( int32_t p = 0; p < ANATOMY_SIDE_PARTS; p++ ) {

		int32_t left = of.parts [ anatomy_part ( 0, p ) ];
		int32_t right = of.parts [ anatomy_part ( 1, p ) ];

		if ( left < 0 || right < 0 )
			continue;

		across [ left ] = right;
		across [ right ] = left;

	}

	of.partners.clear ( );

	for ( int32_t j = 0; j < count; j++ )
		of.partners.push ( -1 );

	for ( int32_t j : bones.order ) {

		int32_t parent = bones.joints [ j ].parent;
		int32_t beside = parent >= 0 ? of.partners [ parent ] : -1;
		int32_t partner = across [ j ] >= 0 ? across [ j ] : names [ j ].side == 0 ? j : -1;

		if ( parent >= 0 && beside < 0 )
			continue;

		for ( int32_t k = 0; partner < 0 && k < count; k++ )
			if ( bones.joints [ k ].parent == beside && names [ k ].side + names [ j ].side == 3 && names [ k ].plain == names [ j ].plain )
				partner = k;

		if ( partner >= 0 && bones.joints [ partner ].parent == beside )
			of.partners [ j ] = partner;

	}

}

void animation::anatomy_finish ( const skeleton& bones, anatomy& of ) {

	int32_t top = of.parts [ ANATOMY_NECK ] >= 0 ? of.parts [ ANATOMY_NECK ] : of.parts [ ANATOMY_HEAD ];
	int32_t hips = of.parts [ ANATOMY_HIPS ];
	stock::list < int32_t > climbed;

	anatomy_pair ( bones, of );
	of.spine.clear ( );

	if ( hips < 0 || top < 0 || !skeletons_above ( bones, hips, top ) )
		return;

	for ( int32_t joint = bones.joints [ top ].parent; joint != hips; joint = bones.joints [ joint ].parent )
		climbed.push ( joint );

	for ( int32_t i = climbed.count ( ) - 1; i >= 0; i-- )
		of.spine.push ( climbed [ i ] );

}

bool animation::anatomy_whole ( const anatomy& of, stock::text& missing ) {

	const int32_t needed [ 6 ] = { ANATOMY_ARM, ANATOMY_FOREARM, ANATOMY_HAND, ANATOMY_THIGH, ANATOMY_SHIN, ANATOMY_FOOT };
	int32_t lacking = of.parts [ ANATOMY_HIPS ] < 0 ? ANATOMY_HIPS : of.parts [ ANATOMY_HEAD ] < 0 ? ANATOMY_HEAD : -1;

	for ( int32_t side = 0; side < 2; side++ )
		for ( int32_t part : needed )
			if ( lacking < 0 && of.parts [ anatomy_part ( side, part ) ] < 0 )
				lacking = anatomy_part ( side, part );

	if ( lacking >= 0 )
		missing = anatomy_part_name ( lacking );

	return lacking < 0;

}

bool animation::anatomy_read ( const char* letters, int32_t size, const skeleton& bones, anatomy& into, stock::text& why ) {

	stock::json_document json;

	if ( size > ANATOMY_FILE_MOST || !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( "the body file cannot be read" );

		return false;

	}

	int32_t parts = stock::json_member ( json, 0, "parts" );

	for ( int32_t p = 0; p < ANATOMY_PARTS; p++ ) {

		stock::text name = anatomy_part_name ( p );
		const char* joint = stock::json_text_of ( json, stock::json_member ( json, parts, name.get ( ) ) );

		if ( !joint )
			continue;

		into.parts [ p ] = joint [ 0 ] ? skeletons_find ( bones, joint ) : -1;

		if ( !joint [ 0 ] || into.parts [ p ] >= 0 )
			continue;

		why = stock::writer ( ).add ( "the body file puts the " ).add ( name ).add ( " on " ).add ( joint ).add ( ", a joint the model does not have" ).take ( );

		return false;

	}

	anatomy_borrows ( letters, size, into.borrowed );
	anatomy_finish ( bones, into );

	return faces_read ( json, stock::json_member ( json, 0, "faces" ), into.faces, why ) && fits_read ( json, stock::json_member ( json, 0, "fits" ), into.fits, why );

}

void animation::anatomy_borrows ( const char* letters, int32_t size, stock::list < stock::text >& out ) {

	stock::json_document json;

	out.clear ( );

	if ( size > ANATOMY_FILE_MOST || !stock::json_read ( letters, size, json ) )
		return;

	int32_t borrowed = stock::json_member ( json, 0, "borrow" );

	for ( int32_t i = 0; stock::json_item ( json, borrowed, i ) >= 0; i++ )
		if ( const char* path = stock::json_text_of ( json, stock::json_item ( json, borrowed, i ) ) )
			out.push ( stock::text ( path ) );

}

void animation::anatomy_write ( const anatomy& from, const skeleton& bones, stock::text& out ) {

	stock::json_writer to;
	anatomy guessed;

	anatomy_make ( bones, guessed );
	to.pretty = true;
	stock::json_begin_object ( to );
	stock::json_key ( to, "parts" );
	stock::json_begin_object ( to );

	for ( int32_t p = 0; p < ANATOMY_PARTS; p++ ) {

		if ( from.parts [ p ] == guessed.parts [ p ] )
			continue;

		stock::json_key ( to, anatomy_part_name ( p ).get ( ) );
		stock::json_write_text ( to, from.parts [ p ] >= 0 ? bones.joints [ from.parts [ p ] ].name.get ( ) : "" );

	}

	stock::json_end ( to );
	stock::json_key ( to, "borrow" );
	stock::json_begin_list ( to );

	for ( const stock::text& path : from.borrowed )
		stock::json_write_text ( to, path.get ( ) );

	stock::json_end ( to );

	if ( !from.faces.empty ( ) ) {

		stock::json_key ( to, "faces" );
		faces_write ( from.faces, to );

	}

	if ( !from.fits.empty ( ) ) {

		stock::json_key ( to, "fits" );
		fits_write ( from.fits, to );

	}

	stock::json_end ( to );
	out = stock::text ( to.out.get ( ), to.out.size ( ) );

}