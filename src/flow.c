#include <math.h>
#include "flow.h"

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

FlowSlot flow_slot(float o) {
    FlowSlot s;
    float a = fabsf(o), c = clampf(o, -1.0f, 1.0f);
    s.x = o * 118.0f + c * 150.0f;
    s.z = -fminf(a, 1.0f) * 230.0f - a * 18.0f;
    s.ry = -c * 62.0f;
    s.y = a * a * 1.6f;
    s.bright = a < 0.5f ? 1.0f : 1.0f - fminf(a, 6.0f) * 0.06f;
    s.visible = a <= 9.0f;
    return s;
}

float flow_step(float pos, float target) {
    float d = target - pos;
    return fabsf(d) < 0.001f ? target : pos + d * 0.16f;
}

int flow_clamp_target(int target, int n) {
    if (n <= 0 || target < 0) return 0;
    return target >= n ? n - 1 : target;
}

void flow_project(FlowSlot s, BoxDims b, int w, int h, float *cx, float *cy, float *hw, float *hh) {
    /* ponytail: Drehung nur über cos(ry) genähert, reicht für Klicks auf Boxen */
    float k = ((float)h / FLOW_VIEW_H) * FLOW_EYE / (FLOW_EYE - s.z);
    *cx = (float)w * 0.5f + s.x * k;
    *cy = (float)h * FLOW_AXIS_Y + (FLOW_ROW_Y + s.y) * k;
    *hw = b.w * 0.5f * cosf(s.ry * 3.14159265f / 180.0f) * k;
    *hh = b.h * 0.5f * k;
}

BoxDims box_dims(float fa, float sa) {
    BoxDims b;
    b.h = 300.0f;
    b.w = b.h * (fa > 0 ? clampf(fa, 0.6f, 0.95f) : 0.7f);
    b.d = b.h * (sa > 0 ? clampf(sa, 0.06f, 0.3f) : 0.16f);
    return b;
}
