/* Host seam for the post-projection billboard regression. The fixture supplies
 * GTE outputs; it does not emulate the GTE or replace any renderer decisions. */
#ifndef PS1_HARNESS_GTE_FIXTURE_H
#define PS1_HARNESS_GTE_FIXTURE_H

void billboard_fixture_project(void *vertex);
#define gte_ldv0(a) billboard_fixture_project(a)
#define gte_ldv3(a, b, c) do { \
    billboard_fixture_project(a); \
    billboard_fixture_project(b); \
    billboard_fixture_project(c); \
} while (0)
#define gte_rtps() ((void)0)
#define gte_rtpt() ((void)0)
#define gte_stsxy(a) ((void)(a))
#define gte_stsz(a) ((void)(a))
#define gte_stsxy3(a, b, c) ((void)(a), (void)(b), (void)(c))
#define gte_stsz3(a, b, c) ((void)(a), (void)(b), (void)(c))
#define gte_SetRotMatrix(a) ((void)(a))
#define gte_SetTransMatrix(a) ((void)(a))
#define gte_SetGeomOffset(a, b) ((void)(a), (void)(b))
#define gte_SetGeomScreen(a) ((void)(a))

#endif
