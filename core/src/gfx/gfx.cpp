#include <string.h>
#include "pge/gfx.h"
#include "pge/hal/display.h"

namespace pge {

static int floorDiv(int a, int b) { int q = a / b; return (a % b < 0) ? q - 1 : q; }

#if defined(__GNUC__)
typedef uint32_t __attribute__((may_alias)) FillWord;
#else
typedef uint32_t FillWord;
#endif

// Pixel pairs as 32-bit stores. Aligned stores only, so Cortex-M0+ never falls back to byte stores.
static void fill16(Color* d, int n, Color c) {
  if (n > 0 && ((uintptr_t)d & 2)) { *d++ = c; n--; }
  const uint32_t v = c * 0x10001u;
  FillWord* p = reinterpret_cast<FillWord*>(d);
  for (; n >= 8; n -= 8, p += 4) { p[0] = v; p[1] = v; p[2] = v; p[3] = v; }
  for (; n >= 2; n -= 2) *p++ = v;
  if (n > 0) *reinterpret_cast<Color*>(p) = c;
}

Canvas::Canvas(Color* buf, int w, int h, int band_y, int band_h, uint32_t seed)
    : buf_(buf), w_(w), h_(h), by_(band_y), bh_(band_h), seed_(seed) {}

bool Canvas::clip(Rect& r) const {
  int x0 = r.x < 0 ? 0 : r.x;
  int y0 = r.y < by_ ? by_ : r.y;
  // 64-bit sums: caller rects may be huge
  long long x1 = (long long)r.x + r.w, y1 = (long long)r.y + r.h;
  if (x1 > w_) x1 = w_;
  if (y1 > by_ + bh_) y1 = by_ + bh_;
  if (r.w <= 0 || r.h <= 0 || x0 >= x1 || y0 >= y1) return false;
  r = Rect{x0, y0, (int)(x1 - x0), (int)(y1 - y0)};
  return true;
}

bool Canvas::visible(Rect r) const { return clip(r); }

void Canvas::fillRect(Rect r, Color c) {
  if (!clip(r)) return;
  Color* row = buf_ + (r.y - by_) * w_ + r.x;
  if (r.w == w_) { fill16(row, r.w * r.h, c); return; }  // full width: the rows are contiguous
  for (int j = 0; j < r.h; j++, row += w_) fill16(row, r.w, c);
}

void Canvas::clear(Color c) { fillRect(Rect{0, by_, w_, bh_}, c); }

// Flags-0 blit with plain pointer steps; a separate function because blit is too big to be inlined into tilemap.
void Canvas::blitPlain(const uint8_t* src, const Color* pal, int sw, int sh, int stride, int x, int y,
                       bool transparent) {
  Rect r{x, y, sw, sh};
  if (!clip(r)) return;
  const uint8_t* srow = src + (r.y - y) * stride + (r.x - x);
  for (int j = 0; j < r.h; j++, srow += stride) {
    Color* drow = buf_ + (r.y + j - by_) * w_ + r.x;
    if (transparent) {
      for (int i = 0; i < r.w; i++) if (srow[i]) drow[i] = pal[srow[i]];
    } else {
      for (int i = 0; i < r.w; i++) drow[i] = pal[srow[i]];
    }
  }
}

// Draws src (sw x sh pixels, row stride `stride`): flips first, then a clockwise rotation from flags bits 2-3.
void Canvas::blit(const uint8_t* src, const Color* pal, int sw, int sh, int stride, int x, int y, uint8_t flags,
                  bool transparent) {
  if (flags == 0) { blitPlain(src, pal, sw, sh, stride, x, y, transparent); return; }
  const int rot = (flags >> 2) & 3;
  Rect r{x, y, (rot & 1) ? sh : sw, (rot & 1) ? sw : sh};
  if (!clip(r)) return;
  // Source index of output pixel (u, v), counted from the output's top-left corner. Affine in u and v, so the
  // loop below steps by constants; the formula is also evaluated one pixel outside, only to get the step.
  auto at = [&](int u, int v) {
    int sx, sy;
    switch (rot) {
      case 0: sx = u; sy = v; break;
      case 1: sx = v; sy = sh - 1 - u; break;
      case 2: sx = sw - 1 - u; sy = sh - 1 - v; break;
      default: sx = sw - 1 - v; sy = u; break;
    }
    if (flags & FlipX) sx = sw - 1 - sx;
    if (flags & FlipY) sy = sh - 1 - sy;
    return sy * stride + sx;
  };
  const int u0 = r.x - x, v0 = r.y - y;
  const int base = at(u0, v0), du = at(u0 + 1, v0) - base, dv = at(u0, v0 + 1) - base;
  for (int j = 0; j < r.h; j++) {
    Color* drow = buf_ + (r.y + j - by_) * w_ + r.x;
    int o = base + j * dv;
    for (int i = 0; i < r.w; i++, o += du) {
      uint8_t idx = src[o];
      if (transparent && idx == 0) continue;
      drow[i] = pal[idx];
    }
  }
}

void Canvas::sprite(const SpriteSheet& s, uint16_t frame, int x, int y, SpriteFlags f) {
  if (frame >= s.frames) return;
  if (s.cols == 0) {
    blit(s.px + (uint32_t)frame * s.w * s.h, s.palette, s.w, s.h, s.w, x, y, f, s.transparent);
    return;
  }
  const uint32_t stride = (uint32_t)s.cols * s.w;
  const uint8_t* src = s.px + (uint32_t)(frame / s.cols) * s.h * stride + (uint32_t)(frame % s.cols) * s.w;
  blit(src, s.palette, s.w, s.h, (int)stride, x, y, f, s.transparent);
}

Rect turnRect(Rect r, int view_w, int view_h, int quarter_turns) {
  switch (quarter_turns & 3) {
    case 1: return Rect{view_h - (r.y + r.h), r.x, r.h, r.w};
    case 2: return Rect{view_w - (r.x + r.w), view_h - (r.y + r.h), r.w, r.h};
    case 3: return Rect{r.y, view_w - (r.x + r.w), r.h, r.w};
    default: return r;
  }
}

void Canvas::tilemap(const TileLayer& l, int cam_x, int cam_y, uint8_t orient) {
  const Tileset& ts = *l.set;
  int tw = ts.tile_w, th = ts.tile_h;
  if (tw == 0 || th == 0) return;
  const int o = orient & 3;
  const int vw = (o & 1) ? h_ : w_, vh = (o & 1) ? w_ : h_;  // visible world size
  // the band undone back into world space (relative to the view's top-left)
  const Rect wb = turnRect(Rect{0, by_, w_, bh_}, w_, h_, (4 - o) & 3);
  // tile rows / columns that touch the band and the screen
  int ty0 = floorDiv(wb.y + cam_y, th), ty1 = floorDiv(wb.y + wb.h - 1 + cam_y, th);
  int tx0 = floorDiv(wb.x + cam_x, tw), tx1 = floorDiv(wb.x + wb.w - 1 + cam_x, tw);
  for (int ty = ty0; ty <= ty1; ty++) {
    if (ty < 0 || ty >= l.h) continue;
    for (int tx = tx0; tx <= tx1; tx++) {
      if (tx < 0 || tx >= l.w) continue;
      uint8_t id = l.tiles[ty * l.w + tx];
      // the tile's world box turned onto the screen; blit turns the pixels the same way
      const Rect s = turnRect(Rect{tx * tw - cam_x, ty * th - cam_y, tw, th}, vw, vh, o);
      blit(ts.px + (uint32_t)id * tw * th, ts.palette, tw, th, tw, s.x, s.y, (uint8_t)(o << 2), ts.transparent);
    }
  }
}

static int64_t floorDiv64(int64_t a, int64_t b) { int64_t q = a / b; return (a % b < 0) ? q - 1 : q; }  // b > 0

// Narrows [lo, hi) to the i with 0 <= v0 + i * d < lim. Linear in i, so both ends inside means all inside; the
// divisions run only for a row that leaves the layer. After it, every value in the span fits in 32 bits.
static void clipSpan(int64_t v0, int32_t d, int64_t lim, int& lo, int& hi) {
  if (lo >= hi) return;
  const int64_t a = v0 + (int64_t)lo * d, b = v0 + (int64_t)(hi - 1) * d;
  if (a >= 0 && a < lim && b >= 0 && b < lim) return;
  if (d == 0) { hi = lo; return; }  // constant and outside
  int64_t first, past;  // first i inside, and the first i after it that is outside
  if (d > 0) { first = -floorDiv64(v0, d); past = -floorDiv64(v0 - lim, d); }
  else { first = floorDiv64(v0 - lim, -d) + 1; past = floorDiv64(v0, -d) + 1; }
  if (first > lo) lo = first > hi ? hi : (int)first;
  if (past < hi) hi = past < lo ? lo : (int)past;
}

// Narrows [lo, hi) to the i with 0 <= a + (i - lo) * d < lim (a is the value at i = lo). 32-bit unsigned division
// only: the Cortex-M4 has it in hardware. The unsigned sums stay in 32 bits for any a: lim is at most 32767 << 16 (layer
// <= 32767 px) and |d| at most 65536 (1 px step), both enforced by tilemapRotated's validity checks.
static void clipSpan32(int32_t a, int32_t d, int32_t lim, int& lo, int& hi) {
  const uint32_t n = (uint32_t)(hi - lo);
  uint32_t first = 0, past = 0;
  if (d > 0) {
    const uint32_t e = (uint32_t)d;
    if (a < 0) first = (0u - (uint32_t)a + e - 1) / e;
    if (a < lim) past = ((uint32_t)lim - (uint32_t)a + e - 1) / e;
  } else if (d < 0) {
    const uint32_t e = 0u - (uint32_t)d;
    if (a >= lim) first = (uint32_t)(a - lim) / e + 1;
    if (a >= 0) past = (uint32_t)a / e + 1;
  } else if (a >= 0 && a < lim) {
    past = n;
  }
  if (first > n) first = n;
  if (past > n) past = n;
  hi = lo + (int)past;
  lo += (int)first;
}

// What a texel fetch of tilemapRotated reads. rowBytes (one tile row of the layer) counts for plain order only.
struct TexSrc {
  const uint8_t* px;
  const uint8_t* tiles;
  uint32_t rowBytes;
  int lw, ws, hs;
};
// The texel fetches: palette index at the layer point (u, v) in Q16, which is inside the layer. "Plain" = the tiles are
// 0, 1, 2, ... in order, so the tile id is the cell index.
// Square plain tiles of 1 << S px: constant shifts keep the whole pixel loop in registers.
template <int S>
struct PlainSquare {
  const uint8_t* px;
  uint32_t rowBytes;
  explicit PlainSquare(const TexSrc& t) : px(t.px), rowBytes(t.rowBytes) {}
  uint8_t operator()(uint32_t u, uint32_t v) const {
    constexpr uint32_t m = (1u << S) - 1;
    return px[(v >> (16 + S)) * rowBytes + ((v >> 16 & m) << S) + ((u >> (16 + S)) << 2 * S) + (u >> 16 & m)];
  }
};
struct PlainAny {
  TexSrc t;
  uint8_t operator()(uint32_t u, uint32_t v) const {
    const uint32_t tx = u >> 16, ty = v >> 16;
    return t.px[(ty >> t.hs) * t.rowBytes + ((ty & ((1u << t.hs) - 1)) << t.ws) + ((tx >> t.ws) << (t.ws + t.hs)) +
                (tx & ((1u << t.ws) - 1))];
  }
};
struct Mapped {
  TexSrc t;
  uint8_t operator()(uint32_t u, uint32_t v) const {
    const uint32_t tx = u >> 16, ty = v >> 16;
    const uint8_t id = t.tiles[(int)(ty >> t.hs) * t.lw + (int)(tx >> t.ws)];
    return t.px[((uint32_t)id << (t.ws + t.hs)) + ((ty & ((1u << t.hs) - 1)) << t.ws) + (tx & ((1u << t.ws) - 1))];
  }
};

// The pixel loop of tilemapRotated, p != end. Not inlined: with the row loop's variables around it GCC keeps part of
// the loop's own state on the stack.
template <class Texel>
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void texSpan(Color* p, Color* end, uint32_t u, uint32_t v, uint32_t du, uint32_t dv, const Color* pal,
                    bool transparent, const TexSrc& src) {
  const Texel texel{src};  // a copy: the Color stores cannot alias it
  if (transparent) {  // index 0 is see-through
    do {
      const uint8_t idx = texel(u, v);
      if (idx) *p = pal[idx];
      u += du, v += dv;
    } while (++p != end);
  } else {
    do {
      *p = pal[texel(u, v)];
      u += du, v += dv;
    } while (++p != end);
  }
}

void tileRowSpans(const TileLayer& l, uint16_t* out) {
  if (!l.set || !l.tiles) return;
  const Tileset& ts = *l.set;
  const int tw = ts.tile_w, th = ts.tile_h;
  if (tw == 0 || th == 0) return;
  for (int ty = 0; ty < l.h; ty++)
    for (int y = 0; y < th; y++, out += 2) {
      uint32_t first = 0xFFFF, past = 0;
      for (int tx = 0; tx < l.w; tx++) {
        const uint8_t* src = ts.px + (uint32_t)l.tiles[ty * l.w + tx] * tw * th + y * tw;
        for (int x = 0; x < tw; x++)
          if (src[x]) {
            const uint32_t at = (uint32_t)(tx * tw + x);
            if (at < first) first = at;
            past = at + 1;
          }
      }
      out[0] = (uint16_t)first;
      out[1] = (uint16_t)past;
    }
}

void Canvas::tilemapRotated(const TileLayer& l, int ax, int ay, int sx, int sy, int cos_q14, int sin_q14) {
  if (!l.set || !l.tiles) return;
  const Tileset& ts = *l.set;
  const int tw = ts.tile_w, th = ts.tile_h;
  if (tw == 0 || th == 0) return;
  // shifts and masks need power-of-two tiles; Q16 in 32 bits needs a layer under 2^15 px and a step of at most 1 px
  if ((tw & (tw - 1)) || (th & (th - 1)) || (int)l.w * tw > 32767 || (int)l.h * th > 32767 || cos_q14 < -16384 ||
      cos_q14 > 16384 || sin_q14 < -16384 || sin_q14 > 16384) {
    drop();
    return;
  }
  int ws = 0, hs = 0;
  while ((1 << ws) < tw) ws++;
  while ((1 << hs) < th) hs++;
  const int64_t limX = (int64_t)((int)l.w * tw) << 16, limY = (int64_t)((int)l.h * th) << 16;
  const int32_t stepX = 4 * cos_q14, stepY = -4 * sin_q14;  // Q16 layer step per screen pixel; 4 * 16384 = 1.0
  // Only the band rows inside the screen box of the turned layer. With U = dx*c + dy*s and V = dy*c - dx*s the layer
  // offsets from the anchor in Q14 (dx, dy = pixel centre - screen point), dy = (s*U + c*V) / (c*c + s*s): exact for
  // any vector, unit or not. A zero vector keeps every row.
  int top = by_, bot = by_ + bh_;
  const int64_t c = cos_q14, s = sin_q14, n2 = c * c + s * s;
  if (n2) {
    const int64_t u0 = (int64_t)ax * -16384, u1 = u0 + (int64_t)((int)l.w * tw) * 16384;
    const int64_t v0 = (int64_t)ay * -16384, v1 = v0 + (int64_t)((int)l.h * th) * 16384;
    const int64_t first = sy + floorDiv64(s * (s < 0 ? u1 : u0) + c * (c < 0 ? v1 : v0), n2);
    const int64_t past = sy + floorDiv64(s * (s < 0 ? u0 : u1) + c * (c < 0 ? v0 : v1), n2) + 1;
    if (first > top) top = first < bot ? (int)first : bot;
    if (past < bot) bot = past > top ? (int)past : top;
  }
  if (top >= bot) return;
  bool plain = true;  // tiles are 0, 1, 2, ... in order: the tile id is the cell index, no lookup needed
  for (int i = 0; i < (int)l.w * l.h && plain; i++) plain = l.tiles[i] == i;
  // locals: a uint16_t Color store may alias the members, which would force a reload every row
  const Color* const pal = ts.palette;
  const bool transparent = ts.transparent;
  const uint16_t* const spans = transparent ? l.row_span : nullptr;
  Color* const buf = buf_;
  const int w = w_, by = by_;
  const TexSrc src{ts.px, l.tiles, (uint32_t)l.w << (ws + hs), l.w, ws, hs};
  const auto span = !plain                ? texSpan<Mapped>
                    : ws == 3 && hs == 3  ? texSpan<PlainSquare<3>>
                    : ws == 4 && hs == 4  ? texSpan<PlainSquare<4>>
                                          : texSpan<PlainAny>;

  // Layer point = anchor (times 65536: no shift of a negative value) + inverse turn of (pixel centre - screen
  // point). With half-pixel integers ox, oy the Q14 vector gives Q16 as 2 * (ox * c + oy * s): exact, so a quarter
  // turn lands on exact half pixels. x0, y0 belong to screen column 0; one row down adds 4 * s, 4 * c.
  const int64_t ox = 1 - 2 * (int64_t)sx, oy = 2 * ((int64_t)top - sy) + 1;
  int64_t x0 = (int64_t)ax * 65536 + 2 * (ox * cos_q14 + oy * sin_q14);
  int64_t y0 = (int64_t)ay * 65536 + 2 * (oy * cos_q14 - ox * sin_q14);
  const auto near = [](int64_t a) { return (uint64_t)(a + (1 << 30)) < (1u << 31); };  // within +-2^30
  for (int y = top; y < bot; y++, x0 += 4 * sin_q14, y0 += 4 * cos_q14) {
    int lo = 0, hi = w;
    // 32-bit divisions unless the row starts far off; then lo * stepY (at most 2^30) cannot overflow either
    if (w <= 16383 && near(x0) && near(y0)) {
      clipSpan32((int32_t)x0, stepX, (int32_t)limX, lo, hi);
      if (lo < hi) clipSpan32((int32_t)y0 + lo * stepY, stepY, (int32_t)limY, lo, hi);
    } else {
      clipSpan(x0, stepX, limX, lo, hi);
      clipSpan(y0, stepY, limY, lo, hi);
    }
    if (lo >= hi) continue;
    // inside the layer, so the low 32 bits are the value
    uint32_t u = (uint32_t)x0 + (uint32_t)lo * (uint32_t)stepX, v = (uint32_t)y0 + (uint32_t)lo * (uint32_t)stepY;
    if (spans) {  // narrow to the non-empty columns of the layer rows this screen row crosses
      int r0 = (int)(v >> 16), r1 = (int)((v + (uint32_t)(hi - 1 - lo) * (uint32_t)stepY) >> 16);
      if (r0 > r1) { const int t = r0; r0 = r1; r1 = t; }
      uint32_t xmin = 0xFFFF, xmax = 0;
      for (int r = r0; r <= r1; r++) {
        const uint32_t first = spans[2 * r], past = spans[2 * r + 1];
        if (first < xmin) xmin = first;
        if (past > xmax) xmax = past;
      }
      if (xmax <= xmin) continue;
      const int from = lo;
      clipSpan32((int32_t)(u - (xmin << 16)), stepX, (int32_t)((xmax - xmin) << 16), lo, hi);
      if (lo >= hi) continue;
      u += (uint32_t)(lo - from) * (uint32_t)stepX;
      v += (uint32_t)(lo - from) * (uint32_t)stepY;
    }
    Color* p = buf + (y - by) * w + lo;
    Color* const end = p + (hi - lo);
    span(p, end, u, v, (uint32_t)stepX, (uint32_t)stepY, pal, transparent, src);
  }
}

int renderFrame(const RenderConfig& cfg, Color* band_buf, uint32_t band_buf_pixels, uint32_t seed,
                RenderFn fn, void* ctx) {
  uint32_t lines = cfg.band_lines > cfg.logical_h ? cfg.logical_h : cfg.band_lines;
  if (lines == 0 || cfg.logical_w == 0 || !band_buf || lines * cfg.logical_w > band_buf_pixels)
    return InvalidArg;
  uint32_t s = cfg.scale;
  if (s < 1 || s > (uint32_t)kMaxScale || cfg.logical_w * s > 0xFFFFu || cfg.logical_h * s > 0xFFFFu)
    return InvalidArg;
  if (s > 1 && (!cfg.stage || (uint64_t)lines * s * cfg.logical_w * s > cfg.stage_pixels)) return InvalidArg;
  uint32_t dw = cfg.logical_w * s;
  pge_hal_display_frame_begin();
  for (uint32_t y = 0; y < cfg.logical_h; y += lines) {
    uint32_t h = cfg.logical_h - y < lines ? cfg.logical_h - y : lines;
    Canvas canvas(band_buf, cfg.logical_w, cfg.logical_h, (int)y, (int)h, seed);
    canvas.clear(cfg.clear_color);
    fn(canvas, ctx);
    Color* out = band_buf;
    if (s > 1) {  // one scaled row, then copies of it
      out = cfg.stage;
      Color* d = out;
      for (uint32_t row = 0; row < h; row++) {
        const Color* src = band_buf + row * cfg.logical_w;
        Color* first = d;
        for (uint32_t x = 0; x < cfg.logical_w; x++)
          for (uint32_t k = 0; k < s; k++) *d++ = src[x];
        for (uint32_t k = 1; k < s; k++, d += dw) memcpy(d, first, dw * sizeof(Color));
      }
    }
    pge_rect r = {0, (uint16_t)(y * s), (uint16_t)dw, (uint16_t)(h * s)};
    int err = pge_hal_display_flush(r, out);
    if (err == 0) err = pge_hal_display_wait();
    if (err != 0) return err;
  }
  pge_hal_display_frame_end();
  return Ok;
}

}  // namespace pge
