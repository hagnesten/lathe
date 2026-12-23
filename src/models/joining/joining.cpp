#include "models/joining/joining.h"
#include "models/facets/facets.h"
#include "stock/essentials/basics/basics.h"

int32_t models::joining_apply ( model& made ) {

	stock::list < bool > moved;
	stock::list < model_part > parts;
	stock::list < uint32_t > indices;
	stock::list < bool > done;

	joining_moved ( made, moved );
	done.fill ( made.parts.count ( ), false );

	for ( int32_t i = 0; i < made.parts.count ( ); i++ ) {

		if ( done [ i ] )
			continue;

		model_part joined = made.parts [ i ];
		int32_t first = indices.count ( );
		bool still = joined.node < 0 || !moved [ joined.node ];

		for ( int32_t k = i; k < made.parts.count ( ); k++ ) {

			const model_part& other = made.parts [ k ];
			bool together = other.node == joined.node || ( still && ( other.node < 0 || !moved [ other.node ] ) );

			if ( done [ k ] || !together || !joining_alike ( joined, other ) )
				continue;

			indices.add ( made.indices.data ( ) + other.first_index, other.index_count );

			if ( k > i && ( !joined.faces.empty ( ) || !other.faces.empty ( ) ) )
				facets_join ( joined, other );

			joined.index_count = indices.count ( ) - first;
			done [ k ] = true;

		}

		joined.first_index = first;
		parts.push ( joined );

	}

	int32_t gone = made.parts.count ( ) - parts.count ( );

	if ( gone == 0 )
		return 0;

	made.parts = stock::move ( parts );
	made.indices = stock::move ( indices );

	return gone;

}

void models::joining_moved ( const model& made, stock::list < bool >& out ) {

	out.fill ( made.nodes.count ( ), false );

	for ( const model_clip& clip : made.clips )
		for ( const model_channel& channel : clip.channels )
			if ( channel.node >= 0 && channel.node < out.count ( ) )
				out [ channel.node ] = true;

	for ( int32_t i = 0; i < made.nodes.count ( ); i++ ) {

		int32_t above = made.nodes [ i ].parent;

		if ( !made.nodes [ i ].weights.empty ( ) )
			out [ i ] = true;

		for ( int32_t depth = 0; depth < MODEL_DEPTH_MOST && above >= 0 && above < out.count ( ) && !out [ i ]; depth++ ) {

			out [ i ] = out [ above ];
			above = made.nodes [ above ].parent;

		}

	}

}

bool models::joining_alike ( const model_part& a, const model_part& b ) {

	for ( int32_t i = 0; i < 4; i++ )
		if ( a.color [ i ] != b.color [ i ] )
			return false;

	for ( int32_t i = 0; i < 3; i++ )
		if ( a.glow [ i ] != b.glow [ i ] )
			return false;

	return a.material == b.material && a.metal == b.metal && a.rough == b.rough && a.image == b.image && a.bumps == b.bumps && a.finish == b.finish && a.bump_scale == b.bump_scale && a.skin == b.skin && a.glow_image == b.glow_image && a.shade_image == b.shade_image && a.shade_strength == b.shade_strength && a.cutout == b.cutout && a.thin == b.thin && a.cards == b.cards;

}