/* Coverflow-Layout und Box-Maße, ohne windows.h (testbar). Werte aus docs/mockup/index.html. */
#ifndef REGAL_FLOW_H
#define REGAL_FLOW_H

typedef struct { float x, y, z, ry, bright; int visible; } FlowSlot;
typedef struct { float w, h, d; } BoxDims;

FlowSlot flow_slot(float offset);            /* offset = index - pos */
float flow_step(float pos, float target);    /* Nachziehen pro Bild, rastet unter 0.001 ein */
int flow_clamp_target(int target, int n);    /* 0..n-1, bei n == 0 immer 0 */
BoxDims box_dims(float fa, float sa);        /* fa/sa 0 = fehlt */

/* Kamera wie im Mockup: 900 Welteinheiten füllen die Bildhöhe, Augabstand 1400,
   Fluchtpunkt bei 42 % von oben, Mitte der Reihe bei 46 %. */
#define FLOW_VIEW_H 900.0f
#define FLOW_EYE 1400.0f
#define FLOW_AXIS_Y 0.42f
#define FLOW_ROW_Y 36.0f       /* (0.46 - 0.42) * 900 */
/* Projizierte Mitte und halbe Ausdehnung der Front in Pixeln (y nach unten), für Mausklicks. */
void flow_project(FlowSlot s, BoxDims b, int w, int h, float *cx, float *cy, float *hw, float *hh);

#endif
