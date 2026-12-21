#include "sim3d.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    Sim3DState sim;

    sim3d_init(&sim);
    assert(sim.printProgress == 0.0f);
    assert(sim.isPlaying == 0);
    assert(sim.printSpeed == 1.0f);

    sim3d_update(&sim, 0.05f);
    assert(sim.printProgress == 0.0f);

    sim3d_start_print(&sim);
    sim3d_update(&sim, 0.05f);
    assert(fabsf(sim.printProgress - 0.005f) < 0.0001f);

    sim3d_pause_print(&sim);
    float pausedProgress = sim.printProgress;
    sim3d_update(&sim, 0.05f);
    assert(sim.printProgress == pausedProgress);

    sim.printSpeed = 2.0f;
    sim3d_start_print(&sim);
    sim3d_update(&sim, 0.05f);
    assert(fabsf(sim.printProgress - 0.015f) < 0.0001f);

    sim.printProgress = 0.995f;
    sim3d_update(&sim, 0.05f);
    assert(sim.printProgress == 1.0f);
    assert(sim.isPlaying == 0);

    sim3d_reset_print(&sim);
    assert(sim.printProgress == 0.0f);
    assert(sim.isPlaying == 0);
    assert(sim.animTime == 0.0f);

    sim3d_start_print(&sim);
    assert(sim.printProgress == 0.0f);
    assert(sim.isPlaying == 1);
    puts("3D printer simulation tests passed.");
    return 0;
}
