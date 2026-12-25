/* Field textures made from the game palette (f3_tex.c). */
#ifndef FIELD3D_F3_TEX_H
#define FIELD3D_F3_TEX_H
#include "f3.h"
/* Make every texture and hand it to f3b_upload. */
void f3_tex_init(void);
/* The window glass for the hour: lit from inside (1) or by day (0). Sends
 * it again only when that changes. */
void f3_tex_evening(int lit);
/* The sign atlas: one word a row. */
enum { F3_SIGN_WORDS = 20 };
int f3_sign_word(const char *name);   /* -1 if the atlas has no such word */
void f3_sign_box(int word, int box[4]); /* texels x0, y0, x1, y1 */
#endif
