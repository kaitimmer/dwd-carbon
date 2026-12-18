/**
 * Daylight layer
 *
 * @author    Kai Timmer
 * @copyright 2026 Kai Timmer
 * @license   https://www.gnu.org/licenses/gpl-3.0.html GPL-3.0-or-later
 * @link      https://github.com/kaitimmer/dwd-carbon
 */

#include "daylight_layer.h"
#include "../generated/icons.h"
#include "graph_common.h"
#include <stddef.h>

struct DaylightLayer {
	Layer *layer;
	uint8_t sunrise_hour;
	uint8_t sunset_hour;
	uint8_t current_hour;
	bool sunrise_approx;
	bool sunset_approx;
};

// Distance from the approximate-hour center at which the solid line stops.
// Dots are drawn at center-2, center, center+2 (centered on the approx hour).
#define DITHER_REACH 4

#if GRAPH_ROUND
#define NOON_MARKER SUN_MARKER
#else
#define NOON_MARKER 4
#endif

// Calculate the current moon phase (0=new, 1=wax crescent, 2=first quarter,
// 3=wax gibbous, 4=full, 5=wan gibbous, 6=last quarter, 7=wan crescent).
// Integer-only adaptation of the classic algorithm, scaled x10000 and
// epoch-offset to year 2000 so all values fit in 32-bit long.
static int prv_moon_phase(void) {
	time_t now = time(NULL);
	struct tm *t = localtime(&now);
	if (!t)
		return 0;
	int year = t->tm_year + 1900;
	int month = t->tm_mon + 1;
	int day = t->tm_mday;
	if (month < 3) {
		year--;
		month += 12;
	}
	month++;
	int yp = year - 2000;
	long jd = 3652500L * yp + 306000L * month + 10000L * day + 364609100L;
	long denom = 295306L; // 29.5305882 * 10000 (lunar cycle)
	long rem = jd % denom;
	int b = (int)((rem * 8L + denom / 2L) / denom);
	return (b >= 8) ? 0 : b;
}

// Draw a circle marker styled by phase:
//   phase 4 (noon): solid white.
//   phase 0-7 (moon): 0=new (dark outline), 4=full (solid white),
//     partial phases fill interior pixel columns from the lit side.
//     r=3 gives interior dx range [-2..+2]; thresholds per phase:
//       waxing  1→dx>=+2  2→dx>=+1  3→dx>=-1
//       waning  5→dx<=+1  6→dx<=-1  7→dx<=-2
// When col==0 also draws the marker peeking from the right edge (wrap).
// Row y of the daylight line at pixel x. Rectangular layouts use one fixed
// row; the round layout follows the inset circle pixel by pixel.
static int prv_line_y(int x, int rect_y) {
#if GRAPH_ROUND
	(void)rect_y;
	return round_arc_y(round_layout_get(), x);
#else
	(void)x;
	return rect_y;
#endif
}

static void prv_hline(GContext *ctx, int x0, int x1, int rect_y) {
#if GRAPH_ROUND
	// 2px thick curve: bridge each x to the previous one so it never breaks.
	const RoundLayout *l = round_layout_get();
	int prev = round_arc_y(l, x0);
	for (int x = x0; x <= x1; x++) {
		int y = round_arc_y(l, x);
		int lo = y < prev ? y : prev;
		int hi = y > prev ? y : prev;
		graphics_draw_line(ctx, GPoint(x, lo), GPoint(x, hi + 1));
		prev = y;
	}
#else
	graphics_draw_line(ctx, GPoint(x0, rect_y), GPoint(x1, rect_y));
#endif
}

// Short vertical tick marking a sunrise/sunset boundary.
static void prv_tick(GContext *ctx, int x, int rect_y) {
	int y = prv_line_y(x, rect_y);
	graphics_draw_line(ctx, GPoint(x, y - 2), GPoint(x, y + 2));
}

// Draw a dithered fade centered at x to indicate an approximate endpoint.
// Three white pixels at offsets -2, 0, +2 create the sparse `——∙∙∙` look.
static void prv_draw_dither_end(GContext *ctx, int x, int rect_y) {
	int line_y = prv_line_y(x, rect_y);
	graphics_context_set_stroke_color(ctx, GColorWhite);
	graphics_context_set_stroke_width(ctx, 1);
	graphics_draw_pixel(ctx, GPoint(x - 2, prv_line_y(x - 2, rect_y)));
	graphics_draw_pixel(ctx, GPoint(x, line_y));
	graphics_draw_pixel(ctx, GPoint(x + 2, prv_line_y(x + 2, rect_y)));
}

#if GRAPH_ROUND
#define SUN_MARKER 8 // noon marker: full disc with rays

// Eight rays around a sun disc of radius 3, from 5px to 6px out.
static void prv_draw_sun_rays(GContext *ctx, GPoint c) {
	static const int8_t s_ray[8][2] = {{1, 0}, {0, 1},  {-1, 0}, {0, -1},
	                                   {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
	graphics_context_set_stroke_color(ctx, GColorWhite);
	graphics_context_set_stroke_width(ctx, 1);
	for (int i = 0; i < 8; i++) {
		int dx = s_ray[i][0], dy = s_ray[i][1];
		int d0 = i < 4 ? 5 : 4, d1 = i < 4 ? 6 : 5;
		graphics_draw_line(ctx, GPoint(c.x + dx * d0, c.y + dy * d0),
		                   GPoint(c.x + dx * d1, c.y + dy * d1));
	}
}
#endif

static void prv_draw_col_marker(GContext *ctx, int col, int phase, int graph_x,
                                int bar_w, int line_y, int layer_w,
                                int wrap_y) {
	// Lit-side threshold indexed by phase (0 and 4 are special-cased below)
	static const int s_thr[8] = {0, 2, 1, -1, 0, 1, -1, -2};
	const int r = 3;
#if GRAPH_ROUND
	bool sun = phase == SUN_MARKER;
	if (sun)
		phase = 4;
#endif
	int xs[2], n = 1;
	xs[0] = graph_x + col * bar_w;
	if (col == 0) {
		xs[1] = layer_w;
		n = 2;
	}
	for (int i = 0; i < n; i++) {
		GPoint pt = GPoint(xs[i], i == 0 ? line_y : wrap_y);
#if GRAPH_ROUND
		// Sit at the column's arc height, nudged inward where the symbol
		// would leave the round display.
		int mx, my;
		round_marker_pos(round_layout_get(), xs[i], &mx, &my);
		pt.x = mx;
		pt.y = my;
#endif

#if GRAPH_ROUND
		// Black halo cuts the arc so the symbol stands clear of it.
		graphics_context_set_fill_color(ctx, GColorBlack);
		graphics_fill_circle(ctx, pt, r + 2);
		if (sun)
			prv_draw_sun_rays(ctx, pt);
#endif
		// Base: black fill + white outline
		graphics_context_set_fill_color(ctx, GColorBlack);
		graphics_fill_circle(ctx, pt, r);
		graphics_context_set_stroke_color(ctx, GColorWhite);
		graphics_context_set_stroke_width(ctx, 1);
		graphics_draw_circle(ctx, pt, r);

		if (phase == 0)
			continue; // new moon: all dark, done

		if (phase == 4) {
			// Full / noon: solid white on top of outline
			graphics_context_set_fill_color(ctx, GColorWhite);
			graphics_fill_circle(ctx, pt, r);
			continue;
		}

		// Partial phases: paint lit interior columns with white horizontal
		// lines. Interior pixels satisfy dx^2 + dy^2 < r^2 (strictly inside
		// outline).
		bool waxing = (phase >= 1 && phase <= 3);
		int thr = s_thr[phase];

		graphics_context_set_stroke_color(ctx, GColorWhite);
		graphics_context_set_stroke_width(ctx, 1);
		for (int dy = -(r - 1); dy <= r - 1; dy++) {
			// Find max dx strictly inside the circle at this row
			int dx_max = 0;
			while ((dx_max + 1) * (dx_max + 1) + dy * dy < r * r)
				dx_max++;
			// Lit x range: waxing fills [thr..+dx_max], waning fills
			// [-dx_max..thr]
			int x_lo = waxing ? thr : -dx_max;
			int x_hi = waxing ? dx_max : thr;
			if (x_lo < -dx_max)
				x_lo = -dx_max;
			if (x_hi > dx_max)
				x_hi = dx_max;
			if (x_lo > x_hi)
				continue;
			graphics_draw_line(ctx, GPoint(pt.x + x_lo, pt.y + dy),
			                   GPoint(pt.x + x_hi, pt.y + dy));
		}
	}
}

static void prv_update_proc(Layer *layer, GContext *ctx) {
	DaylightLayer *dl = *(DaylightLayer **)layer_get_data(layer);
	GRect bounds = layer_get_bounds(layer);
#if GRAPH_ROUND
	const RoundLayout *layout = round_layout_get();
	int graph_x = round_graph_x(layout);
	int graph_w = round_graph_w(layout);
	int bar_w = layout->col_w;
	int x_end = graph_x + graph_w;
	int line_y = 0; // unused: see prv_line_y
	(void)bounds;
	int marker_wrap_y = prv_line_y(x_end - 1, 0);
#else
	int graph_x = GRAPH_OFFSET_X;
	int graph_w = bounds.size.w - graph_x;
	int bar_w = graph_w / GRAPH_HOURS;
	int lh = bounds.size.h;
	int line_y = lh / 2;
	int x_end = bounds.size.w;
	int marker_wrap_y = line_y;
#endif

	int noon_off = (12 - (int)dl->current_hour + 24) % 24;
	int midn_off = (24 - (int)dl->current_hour) % 24;
	int moon_phase = prv_moon_phase();

#if GRAPH_ROUND
	// Faint dotted track: the part of the arc outside daylight.
	graphics_context_set_stroke_color(ctx, PBL_IF_COLOR_ELSE(GColorDarkGray, GColorWhite));
	for (int x = graph_x; x < x_end; x += 4)
		graphics_draw_pixel(ctx, GPoint(x, round_arc_y(layout, x)));
#endif

	// Daylight line
	graphics_context_set_stroke_color(ctx, GColorWhite);
	graphics_context_set_stroke_width(ctx, 1);

	int rise_off = ((int)dl->sunrise_hour - (int)dl->current_hour + 24) % 24;
	int set_off = ((int)dl->sunset_hour - (int)dl->current_hour + 24) % 24;

	int x_rise = graph_x + rise_off * bar_w;
	int x_set = graph_x + set_off * bar_w;

	// Solid-line endpoints, pulled inward when the end is approximate.
	int x_rise_solid = dl->sunrise_approx ? x_rise + DITHER_REACH : x_rise;
	int x_set_solid = dl->sunset_approx ? x_set - DITHER_REACH : x_set;

	if (rise_off < set_off) {
		if (x_rise_solid < x_set_solid) {
			prv_hline(ctx, x_rise_solid, x_set_solid, line_y);
		}
		if (dl->sunrise_approx) {
			prv_draw_dither_end(ctx, x_rise, line_y);
		} else {
			prv_tick(ctx, x_rise, line_y);
		}
		if (dl->sunset_approx) {
			prv_draw_dither_end(ctx, x_set, line_y);
		} else {
			prv_tick(ctx, x_set, line_y);
		}
	} else if (rise_off > set_off) {
		if (set_off > 0) {
			prv_hline(ctx, graph_x, x_set_solid, line_y);
			if (dl->sunset_approx) {
				prv_draw_dither_end(ctx, x_set, line_y);
			} else {
				prv_tick(ctx, x_set, line_y);
			}
		}
		prv_hline(ctx, x_rise_solid, x_end, line_y);
		if (dl->sunrise_approx) {
			prv_draw_dither_end(ctx, x_rise, line_y);
		} else {
			prv_tick(ctx, x_rise, line_y);
		}
	}
	// Markers go last, over the lines (on round they also carry a black
	// halo). The label column is filled black afterwards to clip any bleed.
	prv_draw_col_marker(ctx, noon_off, NOON_MARKER, graph_x, bar_w, line_y,
	                    x_end, marker_wrap_y);
	prv_draw_col_marker(ctx, midn_off, moon_phase, graph_x, bar_w, line_y,
	                    x_end, marker_wrap_y);
}

DaylightLayer *daylight_layer_create(GRect frame) {
	DaylightLayer *dl = malloc(sizeof(DaylightLayer));
	if (!dl)
		return NULL;
	dl->sunrise_hour = 6;
	dl->sunset_hour = 18;
	dl->current_hour = 0;
	dl->sunrise_approx = true;
	dl->sunset_approx = true;

	dl->layer = layer_create_with_data(frame, sizeof(DaylightLayer *));
	*(DaylightLayer **)layer_get_data(dl->layer) = dl;
	layer_set_update_proc(dl->layer, prv_update_proc);
	return dl;
}

void daylight_layer_destroy(DaylightLayer *layer) {
	if (!layer)
		return;
	layer_destroy(layer->layer);
	free(layer);
}

Layer *daylight_layer_get_layer(DaylightLayer *layer) {
	return layer ? layer->layer : NULL;
}

void daylight_layer_set_data(DaylightLayer *layer, uint8_t sunrise_hour,
                             uint8_t sunset_hour, uint8_t current_hour,
                             bool sunrise_approx, bool sunset_approx) {
	if (!layer)
		return;
	layer->sunrise_hour = sunrise_hour;
	layer->sunset_hour = sunset_hour;
	layer->current_hour = current_hour;
	layer->sunrise_approx = sunrise_approx;
	layer->sunset_approx = sunset_approx;
	layer_mark_dirty(layer->layer);
}
