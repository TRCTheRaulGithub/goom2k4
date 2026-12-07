#include <stdlib.h>
#include <string.h>
#include "goom_graphic.h"

extern const struct {
  unsigned int width;
  unsigned int height;
  unsigned int bytes_per_pixel;
  unsigned int rle_size;
  unsigned char rle_pixel[49725];
} the_font;

static Pixel *gfont_surface = NULL;
static int gfont_pos[256];
static int gfont_wid[256];

void gfont_load(void) {
  unsigned int total = the_font.width * the_font.height;
  const unsigned char *ip = the_font.rle_pixel;
  const unsigned char *ip_end = the_font.rle_pixel + the_font.rle_size;
  unsigned int out = 0;
  Pixel prev_pixel;
  int x, c = 33, in_char = 0, start_x = 0;

  if (gfont_surface != NULL)
    return;

  gfont_surface = (Pixel *)calloc(total, sizeof(Pixel));
  if (!gfont_surface)
    return;

  memset(&prev_pixel, 0, sizeof(prev_pixel));

  /* MiniCompress zRLE decoder with BGRA channel alignment for Windows DIB */
  while (ip < ip_end && out < total) {
    unsigned char r = *ip++;
    if (r == 0) {
      if (ip < ip_end) {
        unsigned int cnt = *ip++;
        unsigned int k;
        for (k = 0; k < cnt && out < total; ++k)
          gfont_surface[out++] = prev_pixel;
      }
    } else if (ip + 2 < ip_end) {
      unsigned char g = *ip++;
      unsigned char b = *ip++;
      unsigned char a = *ip++;
      if (a == 0) {
        memset(&prev_pixel, 0, sizeof(prev_pixel));
        gfont_surface[out++] = prev_pixel;
        if (ip < ip_end) {
          unsigned int cnt = *ip++;
          unsigned int k;
          for (k = 0; k < cnt && out < total; ++k)
            gfont_surface[out++] = prev_pixel;
        }
      } else {
        /* Swap R and B for COLOR_BGRA Windows 32-bit DIB */
        prev_pixel.channels.r = b;
        prev_pixel.channels.g = g;
        prev_pixel.channels.b = r;
        prev_pixel.channels.a = a;
        gfont_surface[out++] = prev_pixel;
      }
    }
  }

  memset(gfont_pos, 0, sizeof(gfont_pos));
  memset(gfont_wid, 0, sizeof(gfont_wid));

  /* Scan across the 1277x21 strip for character columns (non-purple, non-empty) */
  for (x = 0; x < (int)the_font.width && c < 127; ++x) {
    int y, has_glyph = 0;
    for (y = 0; y < (int)the_font.height; ++y) {
      Pixel px = gfont_surface[y * the_font.width + x];
      /* Purple separator in BGRA is r=164, g=17, b=121 */
      if (px.channels.a > 16 &&
          !(px.channels.r == 164 && px.channels.g == 17 && px.channels.b == 121)) {
        has_glyph = 1;
        break;
      }
    }
    if (has_glyph && !in_char) {
      in_char = 1;
      start_x = x;
    } else if (!has_glyph && in_char) {
      in_char = 0;
      gfont_pos[c] = start_x;
      gfont_wid[c] = x - start_x;
      c++;
    }
  }
  if (in_char && c < 127) {
    gfont_pos[c] = start_x;
    gfont_wid[c] = (int)the_font.width - start_x;
  }
  gfont_wid[' '] = 8;
}

void goom_draw_text(Pixel *buf, int resolx, int resoly, int x, int y,
                    const char *str, float chspace, int center) {
  int i, len, total_w = 0, cur_x, draw_y;
  int sp = (int)chspace;

  if (!gfont_surface || !buf || !str)
    return;

  len = (int)strlen(str);
  for (i = 0; i < len; ++i) {
    unsigned char ch = (unsigned char)str[i];
    if (ch >= 'a' && ch <= 'z' && gfont_wid[ch] == 0)
      ch -= 32;
    total_w += (gfont_wid[ch] > 0 ? gfont_wid[ch] : 6) + sp;
  }

  cur_x = center ? (x - total_w / 2) : x;
  draw_y = y - (int)the_font.height / 2;

  for (i = 0; i < len; ++i) {
    unsigned char ch = (unsigned char)str[i];
    int gw, gx, fy, fx;
    if (ch >= 'a' && ch <= 'z' && gfont_wid[ch] == 0)
      ch -= 32;
    gw = gfont_wid[ch];
    gx = gfont_pos[ch];
    if (gw <= 0) {
      cur_x += 6 + sp;
      continue;
    }
    for (fy = 0; fy < (int)the_font.height; ++fy) {
      int dy = draw_y + fy;
      if (dy < 0 || dy >= resoly)
        continue;
      for (fx = 0; fx < gw; ++fx) {
        int dx = cur_x + fx;
        Pixel src, dst;
        unsigned int a;
        if (dx < 0 || dx >= resolx)
          continue;
        src = gfont_surface[fy * the_font.width + (gx + fx)];
        if (src.channels.r == 164 && src.channels.g == 17 && src.channels.b == 121)
          continue;
        a = src.channels.a;
        if (a > 0) {
          dst = buf[dy * resolx + dx];
          dst.channels.r = (unsigned char)((src.channels.r * a + dst.channels.r * (255 - a)) >> 8);
          dst.channels.g = (unsigned char)((src.channels.g * a + dst.channels.g * (255 - a)) >> 8);
          dst.channels.b = (unsigned char)((src.channels.b * a + dst.channels.b * (255 - a)) >> 8);
          buf[dy * resolx + dx] = dst;
        }
      }
    }
    cur_x += gw + sp;
  }
}
