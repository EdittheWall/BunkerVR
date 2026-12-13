#include "resolution.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <MinHook.h>
#include "gl_helpers.h"
#include "log.h"
#include "pattern.h"
#include "settings.h"

// The engine's "sizes from the settings": (settings, window size out, back
// buffer size out, drawing size out). The back buffer is the smaller of the
// window and the configured resolution, times the Resolution Scale in steps of
// 5%, in even pixels; the drawing size is the same. Run when the game starts
// and whenever it applies its settings.
static const char* kScreenSizesPattern =
    "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 20 44 8B 51 70 4D 8B F1 49 8B F0 48 8B FA 48 8B D9";

// The engine's copy of a viewport's finished picture to the window: (scene,
// viewport). It fits the picture into the window keeping its shape, with
// black bars where the shapes differ.
static const char* kCopyToScreenPattern =
    "40 55 53 56 57 48 8B EC 48 83 EC 58 48 8B 41 30 48 8B FA 0F 29 74 24 40 48 8B F1 0F 29 7C 24 30 48 8B 58 30";

static const int kSettingsResolutionScale = 0xAC; // float: the game's Resolution Scale (1 = 100%)
static const int kSceneGraphics = 0x30;           // the scene's graphics object
static const int kGraphicsLowLevel = 0x30;        // the graphics object's low-level graphics
static const int kSceneCopiedSize = 0xD8;         // two ints: the size the picture was last copied to the window at
static const int kViewportDrawnAt = 0x98;         // two ints: where the drawn part starts in the back buffer
static const int kViewportDrawnSize = 0xA0;       // two ints: its size (-1 = the back buffer's)
static const int kViewportCopyFilter = 0xA8;      // int: how the copy is filtered
static const int kLowLevelWindowSize = 0x90;      // vtable: the window's size (returns two ints)
static const int kLowLevelScreenSize = 0xA0;      // vtable: the back buffer's size (returns two ints)
static const int kLowLevelCopyToScreen = 0x258;   // vtable: copy a part of the back buffer to a part of the window

typedef void (*ScreenSizesFunction)(void* settings, int* window, int* backBuffer, int* drawing);
typedef void (*CopyToScreenFunction)(void* scene, void* viewport);
typedef const int* (*SizeFunction)(void* lowLevel);
typedef void (*CopyPartFunction)(void* lowLevel, const int* fromAt, const int* fromSize, const int* toAt, const int* toSize, int filter);

static ScreenSizesFunction g_realScreenSizes = nullptr;
static CopyToScreenFunction g_realCopyToScreen = nullptr;
static bool g_installed = false;

static SRWLOCK g_lock = SRWLOCK_INIT;
static int g_wantedWidth = 0, g_wantedHeight = 0;     // the size the eyes need at 100% (0 = the game's own)
static int g_givenForWidth = 0, g_givenForHeight = 0; // the wanted size the engine's sizes were last worked out for
static volatile LONG g_givenWidth = 0, g_givenHeight = 0; // what the engine was last given by the mod (0 = its own)

static int g_asks = 0;               // asks for an apply since the wanted size last changed
static ULONGLONG g_lastAskMs = 0;    // when the scripts were last asked

static int Even(float value)
{
    return 2 * (int)floorf(value * 0.5f + 0.5f);
}

static void HookedScreenSizes(void* settings, int* window, int* backBuffer, int* drawing)
{
    g_realScreenSizes(settings, window, backBuffer, drawing);

    AcquireSRWLockExclusive(&g_lock);
    int wantedWidth = g_wantedWidth, wantedHeight = g_wantedHeight;
    g_givenForWidth = wantedWidth;
    g_givenForHeight = wantedHeight;
    ReleaseSRWLockExclusive(&g_lock);

    if (wantedWidth <= 0 || wantedHeight <= 0 || settings == nullptr || backBuffer == nullptr)
    {
        if (g_givenWidth != 0)
        {
            Log("RESOLUTION: the game's own picture size is back: %d x %d (the window %d x %d).", backBuffer ? backBuffer[0] : 0,
                backBuffer ? backBuffer[1] : 0, window ? window[0] : 0, window ? window[1] : 0);
        }
        InterlockedExchange(&g_givenWidth, 0);
        InterlockedExchange(&g_givenHeight, 0);
        return;
    }

    // The game's Resolution Scale, in its own steps of 5%, within its slider's range.
    float scale = *(const float*)((const char*)settings + kSettingsResolutionScale);
    if (!(scale >= 0.1f)) scale = 0.1f; // (also if it is not a number)
    if (scale > 2.0f) scale = 2.0f;
    scale = floorf(scale * 20.0f + 0.125f) * 0.05f;

    // Never more than 8192 pixels on a side (keeping the shape), never less than 64.
    float width = wantedWidth * scale, height = wantedHeight * scale;
    float largest = width > height ? width : height;
    if (largest > 8192.0f)
    {
        width *= 8192.0f / largest;
        height *= 8192.0f / largest;
    }
    int givenWidth = Even(width), givenHeight = Even(height);
    if (givenWidth < 64) givenWidth = 64;
    if (givenHeight < 64) givenHeight = 64;

    backBuffer[0] = givenWidth;
    backBuffer[1] = givenHeight;
    if (drawing != nullptr)
    {
        drawing[0] = givenWidth;
        drawing[1] = givenHeight;
    }
    if (g_givenWidth != givenWidth || g_givenHeight != givenHeight)
    {
        Log("RESOLUTION: the game's picture is drawn at %d x %d, the headset's own resolution (%d x %d at 100%%) times the "
            "game's Resolution Scale %.0f%%; the window stays %d x %d.",
            givenWidth, givenHeight, wantedWidth, wantedHeight, scale * 100.0f, window ? window[0] : 0, window ? window[1] : 0);
    }
    InterlockedExchange(&g_givenWidth, givenWidth);
    InterlockedExchange(&g_givenHeight, givenHeight);
}

static void HookedCopyToScreen(void* scene, void* viewport)
{
    // The game's own sizes: its own copy, fitted to the window.
    if (g_givenWidth == 0 || scene == nullptr || viewport == nullptr)
    {
        g_realCopyToScreen(scene, viewport);
        return;
    }
    void* graphics = *(void**)((char*)scene + kSceneGraphics);
    void* lowLevel = graphics ? *(void**)((char*)graphics + kGraphicsLowLevel) : nullptr;
    void** vtable = lowLevel ? *(void***)lowLevel : nullptr;
    if (vtable == nullptr)
    {
        g_realCopyToScreen(scene, viewport);
        return;
    }

    // The picture is the shape of the eyes' view, not the window's: stretched
    // over the whole window, so that whatever reads the window sees the whole
    // view (the cutscene screen, the PC's view with the headset off).
    const int* drawn = (const int*)((char*)viewport + kViewportDrawnSize);
    int fromSize[2] = { drawn[0], drawn[1] };
    if (fromSize[0] == -1)
    {
        const int* screen = ((SizeFunction)vtable[kLowLevelScreenSize / 8])(lowLevel);
        fromSize[0] = screen[0];
        fromSize[1] = screen[1];
    }
    const int* window = ((SizeFunction)vtable[kLowLevelWindowSize / 8])(lowLevel);
    int toAt[2] = { 0, 0 };
    int toSize[2] = { window[0], window[1] };
    ((CopyPartFunction)vtable[kLowLevelCopyToScreen / 8])(lowLevel, (const int*)((char*)viewport + kViewportDrawnAt), fromSize, toAt,
                                                          toSize, *(const int*)((char*)viewport + kViewportCopyFilter));
    int* copied = (int*)((char*)scene + kSceneCopiedSize);
    copied[0] = toSize[0];
    copied[1] = toSize[1];

    static bool logged = false;
    if (!logged)
    {
        logged = true;
        Log("RESOLUTION: the game's %d x %d picture is stretched over the %d x %d window (not fitted with black bars).",
            fromSize[0], fromSize[1], toSize[0], toSize[1]);
    }
}

bool ResolutionInstall()
{
    HMODULE game = GetModuleHandleW(nullptr);
    int sizesMatches = 0, copyMatches = 0;
    void* sizes = FindPattern(game, kScreenSizesPattern, &sizesMatches);
    void* copy = FindPattern(game, kCopyToScreenPattern, &copyMatches);
    if (sizesMatches != 1 || copyMatches != 1)
    {
        Log("RESOLUTION ERROR: expected to find the engine's picture sizes and its copy to the window once each, found them %d "
            "and %d times. The game may have been updated; the eyes are drawn at the window's size.",
            sizesMatches, copyMatches);
        return false;
    }

    MH_STATUS status = MH_Initialize();
    if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED)
    {
        Log("RESOLUTION ERROR: could not start the hooking library: %s", MH_StatusToString(status));
        return false;
    }
    status = MH_CreateHook(sizes, (LPVOID)HookedScreenSizes, (LPVOID*)&g_realScreenSizes);
    if (status == MH_OK)
    {
        status = MH_CreateHook(copy, (LPVOID)HookedCopyToScreen, (LPVOID*)&g_realCopyToScreen);
        if (status != MH_OK) MH_RemoveHook(sizes);
    }
    if (status == MH_OK)
    {
        status = MH_EnableHook(sizes);
        if (status == MH_OK)
        {
            status = MH_EnableHook(copy);
            if (status != MH_OK) MH_DisableHook(sizes);
        }
        if (status != MH_OK)
        {
            MH_RemoveHook(sizes);
            MH_RemoveHook(copy);
        }
    }
    if (status != MH_OK)
    {
        Log("RESOLUTION ERROR: could not hook the engine's picture sizes: %s. The eyes are drawn at the window's size.",
            MH_StatusToString(status));
        return false;
    }
    g_installed = true;
    Log("RESOLUTION: hooked the engine's picture sizes at exe+0x%llX and its copy to the window at exe+0x%llX.",
        (unsigned long long)((char*)sizes - (char*)game), (unsigned long long)((char*)copy - (char*)game));
    return true;
}

void ResolutionSetWanted(int width, int height)
{
    if (width <= 0 || height <= 0) width = height = 0;
    AcquireSRWLockExclusive(&g_lock);
    bool changed = width != g_wantedWidth || height != g_wantedHeight;
    g_wantedWidth = width;
    g_wantedHeight = height;
    if (changed) g_asks = 0;
    ReleaseSRWLockExclusive(&g_lock);
    if (changed)
    {
        if (width > 0)
            Log("RESOLUTION: the eyes need a picture of %d x %d at 100%% (the headset's own pixel density, across and up and down).",
                width, height);
        else
            Log("RESOLUTION: the eyes' own picture size is no longer wanted: the game's own sizes at its next settings apply.");
    }
}

bool ResolutionApplyWanted()
{
    if (!g_installed) return false;
    AcquireSRWLockExclusive(&g_lock);
    bool wanted = g_wantedWidth != g_givenForWidth || g_wantedHeight != g_givenForHeight;
    int width = g_wantedWidth, height = g_wantedHeight;
    bool ask = false;
    ULONGLONG now = GetTickCount64();
    if (!wanted)
    {
        g_asks = 0;
    }
    else if (g_asks < 3 && (g_lastAskMs == 0 || now - g_lastAskMs >= 3000))
    {
        ++g_asks;
        g_lastAskMs = now;
        ask = true;
    }
    int asks = g_asks;
    ReleaseSRWLockExclusive(&g_lock);

    if (ask)
    {
        if (width > 0)
            Log("RESOLUTION: the scripts are asked to apply the game's settings, for the eyes' picture size (ask %d).", asks);
        else
            Log("RESOLUTION: the scripts are asked to apply the game's settings, for the game's own picture size (ask %d).", asks);
    }
    return ask;
}

bool ResolutionGiven(int& width, int& height)
{
    width = (int)g_givenWidth;
    height = (int)g_givenHeight;
    return width > 0 && height > 0;
}

// ---------------------------------------------------------------------------
// Dynamic resolution
// ---------------------------------------------------------------------------
// The engine's own dynamic resolution: a viewport with +0x2a set draws at its
// size times the scale at the scene's +0xd0 object's +0x18 (in even pixels),
// into the corner of its pictures; the copy to the window and the post effects
// take that part. Used only while the mod has sized the engine's picture.

static const int kViewportDynamic = 0x2A;  // byte: the viewport draws at the dynamic scale
static const int kSceneDynamic = 0xD0;     // the scene's dynamic resolution object
static const int kDynamicScale = 0x18;     // float in it: the scale

// The steps: each about 15% fewer pixels than the one before (Valve's), never
// below 81% across and up and down (text in the world stays readable).
static const float kDynamicSteps[] = { 1.0f, 0.9325f, 0.8696f, 0.8109f };
static const int kDynamicStepCount = (int)(sizeof(kDynamicSteps) / sizeof(kDynamicSteps[0]));
// Shares of the headset's frame time, for the card's time as the mod measures
// it (the headset software's own work comes on top):
static const double kDynamicOver = 1.00;   // the card alone takes the whole frame: two steps down at once
static const double kDynamicHigh = 0.88;   // too slow: one step down
static const double kDynamicBusy = 0.80;   // busy, and the headset's frames are being missed: one step down
static const double kDynamicRoom = 0.70;   // room to spare, if the next step up is expected under kDynamicBusy
static const int kDynamicAverageOf = 8;    // the card's time is the average of this many frames
static const double kDynamicDownGapMs = 300.0;  // at least this long between steps down
static const double kDynamicUpAfterMs = 1500.0; // a step up only after this long at a step with room all along
static const double kDynamicFailedClimbMs = 4000.0; // a step down this soon after a step up: that climb failed
static const double kDynamicHoldFirstMs = 2000.0, kDynamicHoldLongestMs = 32000.0; // no climb for this long after a step down (doubled after each failed climb)
static const double kDynamicHoldForgetMs = 20000.0; // the hold back to its first length after this long with no step down

static int g_dynamicStep = 0;
static int g_dynamicForced = -1;
static bool g_dynamicFlagOurs = false;
static unsigned long long g_dynamicChangedAt = 0; // the timer's frame the step last changed in (samples before it are left out)
static double g_dynamicChangedMs = 0.0;           // and when
static unsigned long long g_dynamicLastSample = 0;
static double g_dynamicSamples[kDynamicAverageOf] = {}; // the card's newest times since the change (newest first)
static int g_dynamicSampleCount = 0;
static double g_dynamicLastUpMs = -1e9, g_dynamicLastDownMs = -1e9;
static double g_dynamicHoldMs = kDynamicHoldFirstMs, g_dynamicHoldUntilMs = 0.0;
// The headset's missed frames (counted by vr.cpp) over about the last second.
static const int kLateRing = 128;
static double g_lateRingMs[kLateRing] = {};
static unsigned long long g_lateRingCount[kLateRing] = {};
static unsigned long long g_processorRingCount[kLateRing] = {}; // (the processor's frames over the headset's, the same way)
static int g_lateRingNext = 0;
// For the log.
static unsigned long long g_dynamicFramesAt[kDynamicStepCount] = {};
static unsigned long long g_dynamicChanges = 0;
static double g_dynamicBusySum = 0.0;
static unsigned long long g_dynamicBusyCount = 0;
static double g_dynamicBudgetMs = 0.0;
static unsigned long long g_dynamicHeldForProcessor = 0; // frames a step down was left out because the processor was the one late

static double DynamicNowMs()
{
    static LARGE_INTEGER frequency = {};
    if (frequency.QuadPart == 0) QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart * 1000.0 / (double)frequency.QuadPart;
}

static void DynamicSetStep(int step, const char* why, double busyMs)
{
    if (step < 0) step = 0;
    if (step >= kDynamicStepCount) step = kDynamicStepCount - 1;
    if (step == g_dynamicStep) return;
    static int logsLeft = 60; // (then only the summary every ten seconds: ResolutionDynamicLog)
    if (logsLeft > 0 && why != nullptr)
    {
        --logsLeft;
        Log("RESOLUTION: dynamic: %.0f%% to %.0f%% of the picture across and up and down (%s: the card %.2f ms of the "
            "headset's %.2f).",
            kDynamicSteps[g_dynamicStep] * 100.0f, kDynamicSteps[step] * 100.0f, why, busyMs, g_dynamicBudgetMs);
    }
    g_dynamicStep = step;
    g_dynamicChangedAt = GlTimerFrame();
    g_dynamicChangedMs = DynamicNowMs();
    g_dynamicSampleCount = 0;
    ++g_dynamicChanges;
}

// A step down by the controller: a climb it follows soon after failed, and
// the next climb waits twice as long.
static void DynamicStepDown(int steps, const char* why, double busyMs, double nowMs)
{
    if (g_dynamicStep >= kDynamicStepCount - 1) return;
    if (nowMs - g_dynamicLastUpMs < kDynamicFailedClimbMs)
    {
        g_dynamicHoldMs *= 2.0;
        if (g_dynamicHoldMs > kDynamicHoldLongestMs) g_dynamicHoldMs = kDynamicHoldLongestMs;
    }
    g_dynamicHoldUntilMs = nowMs + g_dynamicHoldMs;
    g_dynamicLastDownMs = nowMs;
    DynamicSetStep(g_dynamicStep + steps, why, busyMs);
}

void ResolutionDynamicUpdate(double headsetFrameMs, unsigned long long lateFramesSoFar, unsigned long long processorOverSoFar)
{
    int givenWidth = 0, givenHeight = 0;
    bool on = headsetFrameMs > 1.0 && GetSettings().headsetResolution && GetSettings().dynamicResolution &&
              ResolutionGiven(givenWidth, givenHeight);
    g_dynamicBudgetMs = headsetFrameMs;
    double now = DynamicNowMs();

    // The headset's missed frames over about the last second.
    g_lateRingMs[g_lateRingNext] = now;
    g_lateRingCount[g_lateRingNext] = lateFramesSoFar;
    g_processorRingCount[g_lateRingNext] = processorOverSoFar;
    g_lateRingNext = (g_lateRingNext + 1) % kLateRing;
    unsigned long long lateBefore = lateFramesSoFar, processorBefore = processorOverSoFar;
    for (int i = 0; i < kLateRing; ++i)
    {
        if (g_lateRingMs[i] <= 0.0 || now - g_lateRingMs[i] > 1000.0) continue;
        if (g_lateRingCount[i] < lateBefore) lateBefore = g_lateRingCount[i];
        if (g_processorRingCount[i] < processorBefore) processorBefore = g_processorRingCount[i];
    }
    unsigned long long lateLastSecond = lateFramesSoFar - lateBefore;
    // The processor the one too slow: a smaller picture would not help (only softer).
    bool processorLate = processorOverSoFar - processorBefore >= 3;

    if (!on)
    {
        DynamicSetStep(0, nullptr, 0.0);
        return;
    }
    ++g_dynamicFramesAt[g_dynamicStep];
    if (g_dynamicForced >= 0)
    {
        DynamicSetStep(g_dynamicForced, "held for a test", 0.0);
        return;
    }
    if (now - g_dynamicLastDownMs > kDynamicHoldForgetMs) g_dynamicHoldMs = kDynamicHoldFirstMs;

    // The newest frame the card's time is known for, if it is new and drawn
    // at the step as it is now.
    double busy = 0.0;
    unsigned long long frame = 0;
    if (!GlTimerLatestBusy(busy, frame) || frame <= g_dynamicLastSample) return;
    g_dynamicLastSample = frame;
    if (frame < g_dynamicChangedAt) return;
    g_dynamicBusySum += busy;
    ++g_dynamicBusyCount;
    for (int i = kDynamicAverageOf - 1; i > 0; --i) g_dynamicSamples[i] = g_dynamicSamples[i - 1];
    g_dynamicSamples[0] = busy;
    if (g_dynamicSampleCount < 1000) ++g_dynamicSampleCount;
    if (g_dynamicSampleCount < 4) return;

    // The card's time: the average of the newest frames (one slow frame alone
    // moves nothing), and the slowest of them.
    int count = g_dynamicSampleCount < kDynamicAverageOf ? g_dynamicSampleCount : kDynamicAverageOf;
    double sum = 0.0, slowest = 0.0;
    for (int i = 0; i < count; ++i)
    {
        sum += g_dynamicSamples[i];
        if (g_dynamicSamples[i] > slowest) slowest = g_dynamicSamples[i];
    }
    double average = sum / count;

    // Down: quickly, when the card truly cannot keep up.
    bool downAllowed = now - g_dynamicChangedMs >= kDynamicDownGapMs;
    if (downAllowed && average > kDynamicOver * headsetFrameMs)
    {
        DynamicStepDown(2, "too slow", average, now);
        return;
    }
    bool slow = count >= kDynamicAverageOf && average > kDynamicHigh * headsetFrameMs;
    bool missing = average > kDynamicBusy * headsetFrameMs && lateLastSecond >= 3;
    if (downAllowed && (slow || missing) && processorLate)
    {
        ++g_dynamicHeldForProcessor;
    }
    else if (downAllowed && slow)
    {
        DynamicStepDown(1, "too slow", average, now);
        return;
    }
    else if (downAllowed && missing)
    {
        DynamicStepDown(1, "frames missed", average, now);
        return;
    }

    // Up: slowly, one step, after a while with room all along, when the next
    // step is expected to fit (its pixels against these), and not while held
    // after a step down.
    if (g_dynamicStep > 0 && now >= g_dynamicHoldUntilMs && now - g_dynamicChangedMs >= kDynamicUpAfterMs &&
        count >= kDynamicAverageOf && slowest < kDynamicRoom * headsetFrameMs)
    {
        double ratio = kDynamicSteps[g_dynamicStep - 1] / kDynamicSteps[g_dynamicStep];
        if (average * ratio * ratio < kDynamicBusy * headsetFrameMs)
        {
            g_dynamicLastUpMs = now;
            DynamicSetStep(g_dynamicStep - 1, "room to spare", average);
        }
    }
}
float ResolutionDynamicScale()
{
    return kDynamicSteps[g_dynamicStep];
}

void ResolutionDynamicApply(void* scene, void* viewport)
{
    if (scene == nullptr || viewport == nullptr) return;
    unsigned char* flag = (unsigned char*)viewport + kViewportDynamic;
    void* dynamic = *(void**)((char*)scene + kSceneDynamic);
    float scale = kDynamicSteps[g_dynamicStep];
    if (scale < 1.0f && dynamic != nullptr && g_givenWidth != 0)
    {
        *(float*)((char*)dynamic + kDynamicScale) = scale;
        *flag = 1;
        g_dynamicFlagOurs = true;
    }
    else if (g_dynamicFlagOurs)
    {
        *flag = 0; // (as the settings left it: the mod's settings apply reads the game's dynamic resolution as off in VR)
        g_dynamicFlagOurs = false;
    }
}

void ResolutionDynamicLog()
{
    unsigned long long frames = 0;
    for (int i = 0; i < kDynamicStepCount; ++i) frames += g_dynamicFramesAt[i];
    if (frames > 0)
    {
        Log("RESOLUTION: dynamic, frames at 100%%: %llu, 93%%: %llu, 87%%: %llu, 81%%: %llu; %llu changes; the card %.2f ms a "
            "frame on average (the headset's frame %.2f ms: too slow over %.2f, room under %.2f); the next climb held for "
            "%.0f s after a step down; %llu frames not stepped down as the processor was the one late.",
            g_dynamicFramesAt[0], g_dynamicFramesAt[1], g_dynamicFramesAt[2], g_dynamicFramesAt[3], g_dynamicChanges,
            g_dynamicBusyCount ? g_dynamicBusySum / (double)g_dynamicBusyCount : 0.0, g_dynamicBudgetMs,
            kDynamicHigh * g_dynamicBudgetMs, kDynamicRoom * g_dynamicBudgetMs, g_dynamicHoldMs / 1000.0, g_dynamicHeldForProcessor);
    }
    for (int i = 0; i < kDynamicStepCount; ++i) g_dynamicFramesAt[i] = 0;
    g_dynamicChanges = 0;
    g_dynamicBusySum = 0.0;
    g_dynamicBusyCount = 0;
    g_dynamicHeldForProcessor = 0;
}

void ResolutionDynamicForce(int step)
{
    g_dynamicForced = step >= 0 && step < kDynamicStepCount ? step : -1;
    Log("RESOLUTION: dynamic: %s.", g_dynamicForced >= 0 ? "a step held for a test" : "chooses its step again");
}
