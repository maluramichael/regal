/* Coverflow-Layout und Box-Maße, ohne windows.h (testbar). Werte aus docs/mockup/index.html. */
#ifndef REGAL_FLOW_H
#define REGAL_FLOW_H

typedef struct { float x, y, z, ry, bright; int visible; } FlowSlot;
typedef struct { float w, h, d; } BoxDims;

FlowSlot flow_slot(float offset);            /* offset = index - pos */
float flow_step(float pos, float target);    /* Nachziehen pro Bild, rastet unter 0.001 ein */
int flow_clamp_target(int target, int n);    /* 0..n-1, bei n == 0 immer 0 */
BoxDims box_dims(float fa, float sa);        /* fa/sa 0 = fehlt */

#endif
