#ifndef AUI_DAMAGE_H
#define AUI_DAMAGE_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Zero one state per pair of backing buffers. Fields are private.
 * Each slot accumulates half-open bounds until that slot is repaired. */
typedef struct {
    int width, height;
    int left0, top0, right0, bottom0;
    int left1, top1, right1, bottom1;
} AuiDamage;

/* Call once for the actual writable slot (0 or 1) before each frame.
 * width and height are physical pixels in 1..16384. change covers everything
 * changed since the preceding frame, regardless of slot. It is clipped to
 * the surface. Nonpositive extents are empty. A NULL change invalidates BOTH
 * slots, as does a size change. Use NULL on restore, backing-store replacement
 * or an abandoned repair. Each slot is fully redrawn on its next use.
 * Returns 1 and writes the repair rectangle, 0 and an all-zero rectangle when
 * unchanged, or -1 for invalid state/output pointers, slot or dimensions
 * without modifying anything. change may equal repair. Neither aliases state.
 * The caller owns synchronization, painting and submission. */
int aui_damage(AuiDamage *state, int slot, int width, int height,
               const AuiRect *change, AuiRect *repair);
#ifdef __cplusplus
}
#endif
#endif
