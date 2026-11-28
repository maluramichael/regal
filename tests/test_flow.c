#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/flow.h"

static int fails;
#define NEAR(a, b) do { if (fabsf((a) - (b)) > 0.01f) { printf("FAIL %s:%d %s = %f, erwartet %f\n", __FILE__, __LINE__, #a, (double)(a), (double)(b)); fails++; } } while (0)
#define EQ(a, b) do { if ((a) != (b)) { printf("FAIL %s:%d %s = %d, erwartet %d\n", __FILE__, __LINE__, #a, (int)(a), (int)(b)); fails++; } } while (0)

int main(void) {
    FlowSlot s = flow_slot(0);
    NEAR(s.x, 0); NEAR(s.z, 0); NEAR(s.ry, 0); NEAR(s.bright, 1); EQ(s.visible, 1);
    s = flow_slot(1);
    NEAR(s.x, 268); NEAR(s.z, -248); NEAR(s.ry, -62); NEAR(s.y, 1.6f);
    s = flow_slot(-2);
    NEAR(s.x, -386); NEAR(s.z, -266); NEAR(s.ry, 62); NEAR(s.bright, 0.88f);
    s = flow_slot(0.25f);
    NEAR(s.bright, 1);
    EQ(flow_slot(9.5f).visible, 0);
    EQ(flow_slot(-9).visible, 1);

    NEAR(flow_step(0, 10), 1.6f);
    NEAR(flow_step(4.9995f, 5), 5);

    EQ(flow_clamp_target(5, 0), 0);
    EQ(flow_clamp_target(5, 1), 0);
    EQ(flow_clamp_target(-1, 10), 0);
    EQ(flow_clamp_target(12, 10), 9);

    BoxDims d = box_dims(0.787f, 0.07f);
    NEAR(d.w, 236.1f); NEAR(d.h, 300); NEAR(d.d, 21);
    d = box_dims(0, 0);
    NEAR(d.w, 210); NEAR(d.d, 48);
    d = box_dims(2.0f, 0.9f);
    NEAR(d.w, 285); NEAR(d.d, 90);

    float cx, cy, hw, hh;
    flow_project(flow_slot(0), box_dims(0.7f, 0.16f), 1600, 900, &cx, &cy, &hw, &hh);
    NEAR(cx, 800); NEAR(cy, 414); NEAR(hw, 105); NEAR(hh, 150);
    flow_project(flow_slot(0), box_dims(0.7f, 0.16f), 1920, 1080, &cx, &cy, &hw, &hh);
    NEAR(cx, 960); NEAR(hh, 180);
    flow_project(flow_slot(1), box_dims(0.7f, 0.16f), 1600, 900, &cx, &cy, &hw, &hh);
    NEAR(cx, 800 + 268 * 1400.0f / 1648.0f);
    if (!(hw < 105 && hw > 30)) { printf("FAIL Nachbar hw %f\n", (double)hw); fails++; }

    if (fails) { printf("%d Fehler\n", fails); return 1; }
    printf("test_flow ok\n");
    return 0;
}
