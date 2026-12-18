#include "gui/widgets/slider/slider.h"
#include "stock/math/scalar/scalar.h"

bool gui::slider ( context& ui, const char* key, double value, double least, double most, double& out, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::SLIDER, key, index );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool changed = false;
	double shown = value;

	one.want_width = SLIDER_WIDTH;

	if ( one.hovered && started )
		ui.active = one.id;

	one.pressed = ui.active == one.id && ui.pointer.down;

	const node* before = one.pressed ? nodes_before ( ui, one.id ) : nullptr;

	if ( before && before->width > SLIDER_THUMB && most > least ) {

		double across = ( static_cast < double > ( ui.pointer.x ) - before->x - SLIDER_THUMB * 0.5 ) / ( before->width - SLIDER_THUMB );
		double picked = least + stock::clamp ( across, 0.0, 1.0 ) * ( most - least );

		if ( picked != value ) {

			out = picked;
			shown = picked;
			changed = true;

		}

	}

	one.amount = most > least ? static_cast < float > ( stock::clamp ( ( shown - least ) / ( most - least ), 0.0, 1.0 ) ) : 0.0f;

	return changed;

}