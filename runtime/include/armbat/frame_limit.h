#pragma once

// A cap on how many frames per second the guest may present.
//
// A game written for phones of its time often draws as fast as the panel
// allows, and on a modern 90/120 Hz panel that is far more work than the game
// needs: every extra frame is translated guest code, GL calls and a swap, and
// the phone heats up for it. The limiter waits, on the presenting thread and
// just before the swap, until the next frame is due. While the guest waits it
// runs no code at all, so the CPU and the GPU both get to idle.
//
// The cap is read once, before the guest starts, like every other guest-side
// setting. Zero (the default) leaves presentation exactly as it was.
namespace armbat::frame_limit {

// Frames per second; 0 turns the limiter off. Out-of-range values are clamped
// to a sane range by the caller and again here.
void Configure(int fps);
int Current();

// Called once per presented frame, on the presenting thread, right before the
// swap. Sleeps until the frame is due; returns immediately when the limiter is
// off.
void Pace();

}  // namespace armbat::frame_limit
