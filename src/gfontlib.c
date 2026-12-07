#include "goom_config.h"
#include "gfontrle.h"
#include "gfontlib.h"
#include <string.h>
#include <stdlib.h>

static Pixel  ***font_chars = NULL;
static int    *font_width = NULL;
static int    *font_height = NULL;
static Pixel  ***small_font_chars = NULL;
static int    *small_font_width = NULL;
static int    *small_font_height = NULL;

void gfont_load(void) {
	unsigned char *gfont;
	unsigned int total_bytes = the_font.width * the_font.height * the_font.bytes_per_pixel;
	unsigned int i = 0, j = 0;
	unsigned int nba = 0;
	unsigned int current = 32;
	int *font_pos;

	if (font_chars != NULL)
		return;

	/* Decompress byte-level zero-RLE (zRLE) */
	gfont = (unsigned char *)calloc(total_bytes + 512, 1);
	if (!gfont)
		return;

	while (i < the_font.rle_size && j < total_bytes) {
		unsigned char c = the_font.rle_pixel[i++];
		if (c == 0 && i < the_font.rle_size) {
			unsigned int nb = the_font.rle_pixel[i++];
			while (nb-- && j < total_bytes)
				gfont[j++] = 0;
		} else {
			gfont[j++] = c;
		}
	}

	/* Determine character positions */
	font_height = (int *)calloc(256, sizeof(int));
	small_font_height = (int *)calloc(256, sizeof(int));
	font_width = (int *)calloc(256, sizeof(int));
	small_font_width = (int *)calloc(256, sizeof(int));
	font_chars = (Pixel ***)calloc(256, sizeof(Pixel **));
	small_font_chars = (Pixel ***)calloc(256, sizeof(Pixel **));
	font_pos = (int *)calloc(256, sizeof(int));

	for (i = 0; i < the_font.width && current < 255; i++) {
		unsigned char a = gfont[i * 4 + 3];
		if (a)
			nba++;
		else
			nba = 0;
		if (nba == 2) {
			font_width[current] = i - font_pos[current];
			small_font_width[current] = font_width[current] / 2;
			font_pos[++current] = i;
			font_height[current] = the_font.height - 2;
			small_font_height[current] = font_height[current] / 2;
		}
	}
	font_pos[current] = 0;
	font_height[current] = 0;
	small_font_height[current] = 0;

	/* Load glyphs and convert to machine pixel format */
	for (i = 33; i < current; i++) {
		int x, y;
		int fh = font_height[i];
		int fw = font_width[i];
		int sfh = fh / 2;
		int sfw = fw / 2;

		if (fh <= 0 || fw <= 0)
			continue;

		font_chars[i] = (Pixel **)calloc(fh, sizeof(Pixel *));
		small_font_chars[i] = (Pixel **)calloc(sfh > 0 ? sfh : 1, sizeof(Pixel *));

		for (y = 0; y < fh; y++) {
			font_chars[i][y] = (Pixel *)calloc(fw, sizeof(Pixel));
			for (x = 0; x < fw; x++) {
				unsigned int r, g, b, a;
				size_t idx = (size_t)(y + 2) * (the_font.width * 4) + (size_t)(x * 4 + font_pos[i] * 4);
				r = gfont[idx];
				g = gfont[idx + 1];
				b = gfont[idx + 2];
				a = gfont[idx + 3];
				font_chars[i][y][x].val =
					(r << (ROUGE * 8)) | (g << (VERT * 8)) | (b << (BLEU * 8)) | (a << (ALPHA * 8));
			}
		}

		for (y = 0; y < sfh; y++) {
			small_font_chars[i][y] = (Pixel *)calloc(sfw > 0 ? sfw : 1, sizeof(Pixel));
			for (x = 0; x < sfw; x++) {
				unsigned int r1, g1, b1, a1, r2, g2, b2, a2, r3, g3, b3, a3, r4, g4, b4, a4;
				size_t row1 = (size_t)(2 * (y + 1)) * (the_font.width * 4) + (size_t)(x * 8 + font_pos[i] * 4);
				size_t row2 = (size_t)(2 * y + 3) * (the_font.width * 4) + (size_t)(x * 8 + font_pos[i] * 4);
				r1 = gfont[row1];     g1 = gfont[row1 + 1]; b1 = gfont[row1 + 2]; a1 = gfont[row1 + 3];
				r4 = gfont[row1 + 4]; g4 = gfont[row1 + 5]; b4 = gfont[row1 + 6]; a4 = gfont[row1 + 7];
				r3 = gfont[row2];     g3 = gfont[row2 + 1]; b3 = gfont[row2 + 2]; a3 = gfont[row2 + 3];
				r2 = gfont[row2 + 4]; g2 = gfont[row2 + 5]; b2 = gfont[row2 + 6]; a2 = gfont[row2 + 7];
				small_font_chars[i][y][x].val =
					(((r1 + r2 + r3 + r4) >> 2) << (ROUGE * 8)) |
					(((g1 + g2 + g3 + g4) >> 2) << (VERT * 8)) |
					(((b1 + b2 + b3 + b4) >> 2) << (BLEU * 8)) |
					(((a1 + a2 + a3 + a4) >> 2) << (ALPHA * 8));
			}
		}
	}

	/* Map remaining characters */
	for (i = 0; i < 256; i++) {
		if (font_chars[i] == 0) {
			font_chars[i] = font_chars[42];
			small_font_chars[i] = small_font_chars[42];
			font_width[i] = font_width[42];
			font_pos[i] = font_pos[42];
			font_height[i] = font_height[42];
			small_font_width[i] = small_font_width[42];
			small_font_height[i] = small_font_height[42];
		}
	}

	font_width[32] = (the_font.height / 2) - 1;
	small_font_width[32] = font_width[32] / 2;
	font_chars[32] = 0;
	small_font_chars[32] = 0;

	free(font_pos);
	free(gfont);
}

void goom_draw_text(Pixel *buf, int resolx, int resoly,
                    int x, int y,
                    const char *str, float charspace, int center) {
	float fx = (float)x;
	int fin = 0;

	Pixel ***cur_font_chars;
	int *cur_font_width;
	int *cur_font_height;

	if (!buf || !str)
		return;

	if (resolx > 320) {
		cur_font_chars = font_chars;
		cur_font_width = font_width;
		cur_font_height = font_height;
	} else {
		cur_font_chars = small_font_chars;
		cur_font_width = small_font_width;
		cur_font_height = small_font_height;
	}

	if (cur_font_chars == NULL)
		return;

	if (center) {
		unsigned char *tmp = (unsigned char *)str;
		float lg = -charspace;

		while (*tmp != '\0')
			lg += cur_font_width[*(tmp++)] + charspace;

		fx -= lg / 2;
	}

	while (!fin) {
		unsigned char c = *str;

		x = (int)fx;

		if (c == '\0')
			fin = 1;
		else if (cur_font_chars[c] == 0) {
			fx += cur_font_width[c] + charspace;
		} else {
			int xx, yy;
			int xmin = x;
			int xmax = x + cur_font_width[c];
			int ymin = y - cur_font_height[c];
			int ymax = y;

			yy = ymin;

			if (xmin < 0)
				xmin = 0;

			if (xmin >= resolx - 1)
				return;

			if (xmax >= (int)resolx)
				xmax = resolx - 1;

			if (yy < 0)
				yy = 0;

			if (yy <= (int)resoly - 1) {
				if (ymax >= (int)resoly - 1)
					ymax = resoly - 1;

				for (; yy < ymax; yy++) {
					for (xx = xmin; xx < xmax; xx++) {
						Pixel color = cur_font_chars[c][yy - ymin][xx - x];
						Pixel transparency;
						transparency.val = color.val & A_CHANNEL;
						if (transparency.val) {
							if (transparency.val == A_CHANNEL) {
								buf[yy * resolx + xx] = color;
							} else {
								Pixel back = buf[yy * resolx + xx];
								unsigned int a1 = color.channels.a;
								unsigned int a2 = 255 - a1;
								buf[yy * resolx + xx].channels.r = (unsigned char)((((unsigned int)color.channels.r * a1) + ((unsigned int)back.channels.r * a2)) >> 8);
								buf[yy * resolx + xx].channels.g = (unsigned char)((((unsigned int)color.channels.g * a1) + ((unsigned int)back.channels.g * a2)) >> 8);
								buf[yy * resolx + xx].channels.b = (unsigned char)((((unsigned int)color.channels.b * a1) + ((unsigned int)back.channels.b * a2)) >> 8);
							}
						}
					}
				}
			}
			fx += cur_font_width[c] + charspace;
		}
		str++;
	}
}
