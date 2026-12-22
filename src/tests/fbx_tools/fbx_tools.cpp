#include "tests/fbx_tools/fbx_tools.h"
#include "stock/codecs/base64/base64.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"

void tests::fbx_out_start ( fbx_out& tree, int32_t version ) {

	tree.nodes.clear ( );
	tree.nodes.push ( fbx_out_node ( ) );

	int32_t header = fbx_out_add ( tree, 0, "FBXHeaderExtension" );

	fbx_out_whole ( tree, fbx_out_add ( tree, header, "FBXHeaderVersion" ), 1003, 'I' );
	fbx_out_whole ( tree, fbx_out_add ( tree, header, "FBXVersion" ), version, 'I' );
	fbx_out_leaf_text ( tree, header, "Creator", "Lathe self-test" );
	tree.templates = fbx_out_add ( tree, 0, "Definitions" );
	fbx_out_leaf_whole ( tree, tree.templates, "Version", 100 );
	tree.objects = fbx_out_add ( tree, 0, "Objects" );
	tree.links = fbx_out_add ( tree, 0, "Connections" );

}

int32_t tests::fbx_out_add ( fbx_out& tree, int32_t parent, const char* name ) {

	fbx_out_node made;
	int32_t at = tree.nodes.count ( );

	made.name = stock::text ( name );
	tree.nodes.push ( stock::move ( made ) );
	tree.nodes [ parent ].children.push ( at );

	return at;

}

void tests::fbx_out_whole ( fbx_out& tree, int32_t node, int64_t value, char kind ) {

	fbx_out_value made;

	made.kind = kind;
	made.whole = value;
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

void tests::fbx_out_real ( fbx_out& tree, int32_t node, double value ) {

	fbx_out_value made;

	made.kind = 'D';
	made.real = value;
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

void tests::fbx_out_text ( fbx_out& tree, int32_t node, const char* value ) {

	fbx_out_value made;

	made.kind = 'S';
	made.letters = stock::text ( value );
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

void tests::fbx_out_named ( fbx_out& tree, int32_t node, const char* name, const char* kind ) {

	fbx_out_value made;

	made.kind = 'N';
	made.letters = stock::text ( name );
	made.second = stock::text ( kind );
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

void tests::fbx_out_raw ( fbx_out& tree, int32_t node, const stock::list < uint8_t >& bytes ) {

	fbx_out_value made;

	made.kind = 'R';
	made.bytes = bytes;
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

void tests::fbx_out_reals ( fbx_out& tree, int32_t node, const double* values, int32_t count, char kind ) {

	fbx_out_value made;

	made.kind = kind;
	made.reals.add ( values, count );
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

void tests::fbx_out_wholes ( fbx_out& tree, int32_t node, const int64_t* values, int32_t count, char kind ) {

	fbx_out_value made;

	made.kind = kind;
	made.wholes.add ( values, count );
	tree.nodes [ node ].values.push ( stock::move ( made ) );

}

int32_t tests::fbx_out_leaf_text ( fbx_out& tree, int32_t parent, const char* name, const char* value ) {

	int32_t made = fbx_out_add ( tree, parent, name );

	fbx_out_text ( tree, made, value );

	return made;

}

int32_t tests::fbx_out_leaf_whole ( fbx_out& tree, int32_t parent, const char* name, int64_t value ) {

	int32_t made = fbx_out_add ( tree, parent, name );

	fbx_out_whole ( tree, made, value, 'I' );

	return made;

}

int32_t tests::fbx_out_leaf_reals ( fbx_out& tree, int32_t parent, const char* name, const double* values, int32_t count ) {

	int32_t made = fbx_out_add ( tree, parent, name );

	fbx_out_reals ( tree, made, values, count, 'd' );

	return made;

}

int32_t tests::fbx_out_leaf_wholes ( fbx_out& tree, int32_t parent, const char* name, const int64_t* values, int32_t count, char kind ) {

	int32_t made = fbx_out_add ( tree, parent, name );

	fbx_out_wholes ( tree, made, values, count, kind );

	return made;

}

int32_t tests::fbx_out_object ( fbx_out& tree, const char* type, int64_t id, const char* name, const char* kind, const char* subclass ) {

	int32_t made = fbx_out_add ( tree, tree.objects, type );

	fbx_out_whole ( tree, made, id, 'L' );
	fbx_out_named ( tree, made, name, kind );
	fbx_out_text ( tree, made, subclass );

	return made;

}

int32_t tests::fbx_out_properties ( fbx_out& tree, int32_t object ) {

	for ( int32_t child : tree.nodes [ object ].children )
		if ( tree.nodes [ child ].name == "Properties70" )
			return child;

	return fbx_out_add ( tree, object, "Properties70" );

}

int32_t tests::fbx_out_property ( fbx_out& tree, int32_t properties, const char* name, const char* type, const char* label, const char* flags ) {

	int32_t made = fbx_out_add ( tree, properties, "P" );

	fbx_out_text ( tree, made, name );
	fbx_out_text ( tree, made, type );
	fbx_out_text ( tree, made, label );
	fbx_out_text ( tree, made, flags );

	return made;

}

void tests::fbx_out_number ( fbx_out& tree, int32_t properties, const char* name, double value ) {

	fbx_out_real ( tree, fbx_out_property ( tree, properties, name, "double", "Number", "" ), value );

}

void tests::fbx_out_integer ( fbx_out& tree, int32_t properties, const char* name, int64_t value ) {

	fbx_out_whole ( tree, fbx_out_property ( tree, properties, name, "int", "Integer", "" ), value, 'I' );

}

void tests::fbx_out_time ( fbx_out& tree, int32_t properties, const char* name, int64_t value ) {

	fbx_out_whole ( tree, fbx_out_property ( tree, properties, name, "KTime", "Time", "" ), value, 'L' );

}

void tests::fbx_out_vector ( fbx_out& tree, int32_t properties, const char* name, double x, double y, double z ) {

	bool local = stock::starts ( name, "Lcl " );
	int32_t made = fbx_out_property ( tree, properties, name, local ? name : "Vector3D", local ? "" : "Vector", local ? "A" : "" );

	fbx_out_real ( tree, made, x );
	fbx_out_real ( tree, made, y );
	fbx_out_real ( tree, made, z );

}

void tests::fbx_out_link ( fbx_out& tree, int64_t child, int64_t parent, const char* property ) {

	int32_t made = fbx_out_add ( tree, tree.links, "C" );

	fbx_out_text ( tree, made, property ? "OP" : "OO" );
	fbx_out_whole ( tree, made, child, 'L' );
	fbx_out_whole ( tree, made, parent, 'L' );

	if ( property )
		fbx_out_text ( tree, made, property );

}

void tests::fbx_out_settings ( fbx_out& tree, int64_t up, int64_t up_sign, int64_t front, int64_t front_sign, int64_t coord, int64_t coord_sign, double unit ) {

	int32_t settings = fbx_out_add ( tree, 0, "GlobalSettings" );
	int32_t properties = 0;

	fbx_out_leaf_whole ( tree, settings, "Version", 1000 );
	properties = fbx_out_add ( tree, settings, "Properties70" );
	fbx_out_integer ( tree, properties, "UpAxis", up );
	fbx_out_integer ( tree, properties, "UpAxisSign", up_sign );
	fbx_out_integer ( tree, properties, "FrontAxis", front );
	fbx_out_integer ( tree, properties, "FrontAxisSign", front_sign );
	fbx_out_integer ( tree, properties, "CoordAxis", coord );
	fbx_out_integer ( tree, properties, "CoordAxisSign", coord_sign );
	fbx_out_number ( tree, properties, "UnitScaleFactor", unit );
	fbx_out_integer ( tree, properties, "TimeMode", 6 );

}

int32_t tests::fbx_out_template ( fbx_out& tree, const char* type, const char* kind ) {

	int32_t object = fbx_out_add ( tree, tree.templates, "ObjectType" );
	int32_t made = 0;

	fbx_out_text ( tree, object, type );
	made = fbx_out_add ( tree, object, "PropertyTemplate" );
	fbx_out_text ( tree, made, kind );

	return fbx_out_add ( tree, made, "Properties70" );

}

void tests::fbx_out_number_bytes ( stock::list < uint8_t >& out, uint64_t value, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::fbx_out_binary ( const fbx_out& tree, int32_t version, stock::list < uint8_t >& out ) {

	bool wide = version >= 7500;

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( "Kaydara FBX Binary  " ), 20 );
	out.push ( 0 );
	out.push ( 0x1A );
	out.push ( 0 );
	fbx_out_number_bytes ( out, static_cast < uint32_t > ( version ), 4 );

	for ( int32_t child : tree.nodes [ 0 ].children )
		fbx_out_record ( tree, child, wide, out );

	for ( int32_t i = 0; i < ( wide ? 25 : 13 ) + 32; i++ )
		out.push ( 0 );

}

void tests::fbx_out_record ( const fbx_out& tree, int32_t node, bool wide, stock::list < uint8_t >& out ) {

	const fbx_out_node& one = tree.nodes [ node ];
	int32_t size = wide ? 8 : 4;
	int32_t head = out.count ( );

	for ( int32_t i = 0; i < size * 3; i++ )
		out.push ( 0 );

	out.push ( static_cast < uint8_t > ( one.name.size ( ) ) );
	out.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) );

	int32_t values = out.count ( );

	for ( const fbx_out_value& value : one.values ) {

		char kind = value.kind == 'N' ? 'S' : value.kind == 'K' ? 'C' : value.kind;

		out.push ( static_cast < uint8_t > ( kind ) );

		if ( kind == 'Y' || kind == 'C' || kind == 'I' || kind == 'L' ) {

			fbx_out_number_bytes ( out, static_cast < uint64_t > ( value.whole ), kind == 'Y' ? 2 : kind == 'C' ? 1 : kind == 'I' ? 4 : 8 );

		} else if ( kind == 'F' ) {

			fbx_out_number_bytes ( out, stock::float_bits ( static_cast < float > ( value.real ) ), 4 );

		} else if ( kind == 'D' ) {

			fbx_out_number_bytes ( out, stock::double_bits ( value.real ), 8 );

		} else if ( kind == 'S' ) {

			stock::list < uint8_t > letters;

			letters.add ( reinterpret_cast < const uint8_t* > ( value.letters.get ( ) ), value.letters.size ( ) );

			if ( value.kind == 'N' ) {

				letters.push ( 0 );
				letters.push ( 1 );
				letters.add ( reinterpret_cast < const uint8_t* > ( value.second.get ( ) ), value.second.size ( ) );

			}

			fbx_out_number_bytes ( out, static_cast < uint32_t > ( letters.count ( ) ), 4 );
			out.add ( letters.data ( ), letters.count ( ) );

		} else if ( kind == 'R' ) {

			fbx_out_number_bytes ( out, static_cast < uint32_t > ( value.bytes.count ( ) ), 4 );
			out.add ( value.bytes.data ( ), value.bytes.count ( ) );

		} else {

			stock::list < uint8_t > raw;
			bool reals = kind == 'd' || kind == 'f';
			int32_t count = reals ? value.reals.count ( ) : value.wholes.count ( );

			for ( int32_t i = 0; i < count; i++ ) {

				if ( kind == 'd' )
					fbx_out_number_bytes ( raw, stock::double_bits ( value.reals [ i ] ), 8 );
				else if ( kind == 'f' )
					fbx_out_number_bytes ( raw, stock::float_bits ( static_cast < float > ( value.reals [ i ] ) ), 4 );
				else
					fbx_out_number_bytes ( raw, static_cast < uint64_t > ( value.wholes [ i ] ), kind == 'l' ? 8 : kind == 'b' ? 1 : 4 );

			}

			stock::list < uint8_t > packed;

			if ( tree.packed )
				stock::deflate_zlib ( raw.data ( ), raw.count ( ), packed );

			const stock::list < uint8_t >& sent = tree.packed ? packed : raw;

			fbx_out_number_bytes ( out, static_cast < uint32_t > ( count ), 4 );
			fbx_out_number_bytes ( out, tree.packed ? 1u : 0u, 4 );
			fbx_out_number_bytes ( out, static_cast < uint32_t > ( sent.count ( ) ), 4 );
			out.add ( sent.data ( ), sent.count ( ) );

		}

	}

	int32_t length = out.count ( ) - values;

	for ( int32_t child : one.children )
		fbx_out_record ( tree, child, wide, out );

	if ( !one.children.empty ( ) )
		for ( int32_t i = 0; i < size * 3 + 1; i++ )
			out.push ( 0 );

	uint8_t* at = out.data ( ) + head;

	if ( wide ) {

		stock::write_le64 ( at, static_cast < uint64_t > ( out.count ( ) ) );
		stock::write_le64 ( at + 8, static_cast < uint64_t > ( one.values.count ( ) ) );
		stock::write_le64 ( at + 16, static_cast < uint64_t > ( length ) );

	} else {

		stock::write_le32 ( at, static_cast < uint32_t > ( out.count ( ) ) );
		stock::write_le32 ( at + 4, static_cast < uint32_t > ( one.values.count ( ) ) );
		stock::write_le32 ( at + 8, static_cast < uint32_t > ( length ) );

	}

}

void tests::fbx_out_ascii ( const fbx_out& tree, int32_t version, stock::list < uint8_t >& out ) {

	stock::writer text;

	text.add ( "; FBX " ).number ( version / 1000 ).letter ( '.' ).number ( version / 100 % 10 ).add ( ".0 project file\n; written by the Lathe self-test\n\n" );

	for ( int32_t child : tree.nodes [ 0 ].children )
		fbx_out_ascii_node ( tree, child, 0, text );

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( text.get ( ) ), text.size ( ) );

}

void tests::fbx_out_ascii_node ( const fbx_out& tree, int32_t node, int32_t depth, stock::writer& out ) {

	const fbx_out_node& one = tree.nodes [ node ];
	bool listed = one.values.count ( ) == 1 && ( one.values [ 0 ].kind == 'd' || one.values [ 0 ].kind == 'f' || one.values [ 0 ].kind == 'i' || one.values [ 0 ].kind == 'l' || one.values [ 0 ].kind == 'b' );

	out.repeat ( '\t', depth ).add ( one.name ).letter ( ':' );

	if ( listed ) {

		const fbx_out_value& array = one.values [ 0 ];
		bool reals = array.kind == 'd' || array.kind == 'f';
		int32_t count = reals ? array.reals.count ( ) : array.wholes.count ( );

		out.add ( " *" ).number ( count ).add ( " {\n" ).repeat ( '\t', depth + 1 ).add ( "a: " );

		for ( int32_t i = 0; i < count; i++ ) {

			if ( i > 0 )
				out.add ( i % FBX_TOOLS_LINE_VALUES == 0 ? ",\n" : "," );

			if ( i > 0 && i % FBX_TOOLS_LINE_VALUES == 0 )
				out.repeat ( '\t', depth + 1 );

			if ( reals )
				out.real ( array.reals [ i ] );
			else
				out.number ( array.wholes [ i ] );

		}

		out.letter ( '\n' ).repeat ( '\t', depth ).add ( "}\n" );

		return;

	}

	for ( int32_t i = 0; i < one.values.count ( ); i++ ) {

		out.add ( i == 0 ? " " : ", " );
		fbx_out_ascii_value ( one.values [ i ], depth + 1, out );

	}

	if ( one.children.empty ( ) ) {

		out.letter ( '\n' );

		return;

	}

	out.add ( " {\n" );

	for ( int32_t child : one.children )
		fbx_out_ascii_node ( tree, child, depth + 1, out );

	out.repeat ( '\t', depth ).add ( "}\n" );

}

void tests::fbx_out_ascii_value ( const fbx_out_value& value, int32_t depth, stock::writer& out ) {

	if ( value.kind == 'Y' || value.kind == 'C' || value.kind == 'I' || value.kind == 'L' ) {

		out.number ( value.whole );

	} else if ( value.kind == 'F' || value.kind == 'D' ) {

		out.real ( value.real );

	} else if ( value.kind == 'K' ) {

		out.letter ( static_cast < char > ( value.whole ) );

	} else if ( value.kind == 'R' ) {

		stock::text coded = stock::base64_write ( value.bytes.data ( ), value.bytes.count ( ) );

		out.letter ( ',' );

		for ( int32_t at = 0; at < coded.size ( ); at += 64 ) {

			out.add ( at == 0 ? "\n" : ",\n" ).repeat ( '\t', depth ).letter ( '"' );
			out.add ( coded.get ( ) + at, stock::min ( 64, coded.size ( ) - at ) ).letter ( '"' );

		}

	} else {

		stock::text whole = value.letters;

		out.letter ( '"' );

		if ( value.kind == 'N' )
			out.add ( value.second ).add ( "::" );

		for ( int32_t i = 0; i < whole.size ( ); i++ ) {

			if ( whole [ i ] == '"' )
				out.add ( "&quot;" );
			else
				out.letter ( whole [ i ] );

		}

		out.letter ( '"' );

	}

}