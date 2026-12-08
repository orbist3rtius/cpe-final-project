/*
 * caterpillar_assembly.s
 *
 *  Created on: Dec 7, 2026
 *      Author: isost
 */

.syntax unified
  .cpu cortex-m4
  .thumb

  .global asm_calc_distance
  .type asm_calc_distance, %function

/* int8_t asm_calc_distance(const Player *player)
 * R0 = const Player *player
 * Returns Manhattan distance to (2, 4) in R0
 */
asm_calc_distance:
  ldrsb r1, [r0, #0]      /* r1 = player->x (sign-extended int8_t) */
  subs  r1, r1, #2        /* r1 = dx = player->x - NECTAR_X */
  cmp   r1, #0
  it    lt
  rsblt r1, r1, #0        /* if (dx < 0) dx = -dx */

  ldrsb r2, [r0, #1]      /* r2 = player->y (sign-extended int8_t) */
  subs  r2, r2, #4        /* r2 = dy = player->y - NECTAR_Y */
  cmp   r2, #0
  it    lt
  rsblt r2, r2, #0        /* if (dy < 0) dy = -dy */

  add   r0, r1, r2        /* r0 = dx + dy */
  sxtb  r0, r0            /* sign-extend result to int8_t */
  bx    lr
