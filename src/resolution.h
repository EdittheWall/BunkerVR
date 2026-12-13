#pragma once

// The eyes' pictures at the headset's own resolution.
//
// The game draws its world into a picture of its own (the engine's "back
// buffer") at the window's size times its Resolution Scale, and then copies
// that into the window. In VR that size has nothing to do with the headset:
// the eyes' view is taller than it is wide, so a window-shaped picture gives
// far fewer pixels up and down than the headset asks for, and more across.
//
// These hooks give the engine the size of picture the headset needs instead
// (worked out in vr.cpp from the headset's recommended size and its lenses'
// angles, at the density it asks for), times the game's Resolution Scale, whenever
// the game applies its settings: the engine then makes its pictures at that
// size itself, exactly as it does when a player changes the resolution in
// its Options. While the mod has set the size, the copy to the window
// stretches the picture over the whole window instead of fitting it in with
// black bars, so everything that reads the window still sees the whole view.

// Finds and hooks the two engine functions, logging what it does. Returns
// false (and changes nothing) if either cannot be found.
bool ResolutionInstall();

// The size of picture the eyes need at 100% (even numbers), or 0 x 0 for the
// game's own sizes (VR not running, or the setting off). Takes effect the
// next time the game applies its settings (ResolutionApplyWanted).
void ResolutionSetWanted(int width, int height);

// For the scripts (cVR_PictureSizeApply): true when the game's settings
// should be applied once now, because the size the mod wants is not the one
// the engine was last given. Asked again at most every three seconds, and
// three times at most for one size.
bool ResolutionApplyWanted();

// The size the engine's picture was last given by the mod (true only if the
// mod set it, rather than the game's own settings).
bool ResolutionGiven(int& width, int& height);

// Dynamic resolution: while the graphics card takes too long over a frame,
// the world is drawn into a smaller part of the engine's picture, the way the
// engine's own dynamic resolution does it (nothing is made again), and the
// headset is told which part (resolution steps of about 15% fewer pixels, at
// most three below the player's own size: 81% of it across and up and down).
// Like Valve's adaptive quality it goes down quickly and up slowly, on the
// card's time averaged over 8 frames against the headset's frame time: down two
// steps when the card alone takes the whole frame, one when it is over 88% of
// it, or over 80% while the headset's frames are being missed; up one step only
// after 1.5 s at a step with room all along (every frame under 70%) and when
// the next step's pixels are expected to fit under 80%. After a step down no
// climb for 2 s, doubled (up to 32 s) each time a climb has to be undone within
// 4 s, so it never swings up and down (the card's time the mod measures leaves
// out the headset software's own work, which grows when frames are missed).
// While the processor is the one too slow (3 frames or more in the last second
// whose processor work alone took longer than the headset's frame), a smaller
// picture cannot help: it goes down only if the card alone takes the whole
// frame.
//
// ResolutionDynamicUpdate: once a frame, before the world is drawn, with the
// headset's own frame time in ms (0: not in VR, which puts it back to the
// whole picture), the headset's frames missed so far but for the processor's,
// and the frames so far whose processor work took longer than the headset's.
// ResolutionDynamicApply: just before the world is drawn,
// puts the share into the engine (the viewport's dynamic flag and the scene's
// dynamic scale), or takes it out again. ResolutionDynamicLog: the last ten
// seconds, for the log. ResolutionDynamicForce: a testing aid, a step held
// (0 to 3), or -1 to let it choose again.
void ResolutionDynamicUpdate(double headsetFrameMs, unsigned long long lateFramesSoFar, unsigned long long processorOverSoFar);
void ResolutionDynamicApply(void* scene, void* viewport);
float ResolutionDynamicScale();
void ResolutionDynamicLog();
void ResolutionDynamicForce(int step);
