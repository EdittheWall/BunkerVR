#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include <MinHook.h>

#include "log.h"
#include "standin_watch.h"

// Only in a run with the stand-in OpenXR runtime, to find the cause of single stalls of 200
// to 430 ms. Nothing here runs when the game is played in a real headset.
//
// When no frame has been finished for a while, a thread of its own suspends the drawing
// thread for a moment, copies the top of its stack, resumes it, and only then logs the
// return addresses it found there. Nothing that could wait for the suspended thread is done
// while it is suspended (no log, no memory allocated). Scanning the stack for values that
// point into the game's code, instead of unwinding it properly, can also show stale values:
// trust the ones that repeat. A stop that passes 10 s is a hang, most likely a wait for a lock
// another thread holds: then every other thread of the game is looked at once too.

static volatile LONGLONG g_lastFrameTicks = 0;
static volatile DWORD g_frameThread = 0;
static LONGLONG g_ticksPerMs = 1;

typedef HANDLE(WINAPI* CreateFileWFn)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static CreateFileWFn g_realCreateFileW = nullptr;
static volatile LONG g_fileLinesLeft = 40000;

static HANDLE WINAPI HookedCreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    // Leaves out the stand-in runtime's own files, which are read many times a second.
    if (name && (access & GENERIC_READ) && !wcsstr(name, L"\\fakexr\\") && !wcsstr(name, L"\\\\.\\") && InterlockedDecrement(&g_fileLinesLeft) > 0)
        Log("STOPWATCH: opens %ls%s", name, GetCurrentThreadId() == g_frameThread ? " (on the drawing thread)" : "");
    return g_realCreateFileW(name, access, share, security, disposition, flags, templateFile);
}

// The game's exe and the mod's own DLL in memory.
static unsigned long long g_image = 0, g_imageSize = 0;
static unsigned long long g_mod = 0, g_modSize = 0;

static unsigned long long ImageSize(const char* base)
{
    const IMAGE_NT_HEADERS* headers = (const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    return headers->OptionalHeader.SizeOfImage;
}

// Where an address is: in the game's exe, the offset into it as plain hex (what
// tools\addr2func.ps1 and tools\fakexr\stops.ps1 read); elsewhere the module's file name and
// the offset into it, so a wait in a system or sound DLL names that DLL.
static void PlaceOf(unsigned long long address, char* out, size_t size)
{
    if (address >= g_image && address < g_image + g_imageSize)
    {
        snprintf(out, size, "%llx", address - g_image);
        return;
    }
    HMODULE module = nullptr;
    char path[MAX_PATH];
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)address, &module)
        && GetModuleFileNameA(module, path, MAX_PATH))
    {
        const char* name = strrchr(path, '\\');
        snprintf(out, size, "%s+%llx", name ? name + 1 : path, address - (unsigned long long)module);
    }
    else snprintf(out, size, "?%llx", address);
}

// Stops a thread for a moment and copies where it is and the top of its stack. Nothing that
// could wait for the stopped thread is done meanwhile (no log, no memory allocated). The
// number of stack values copied, or -1 when the thread could not be stopped.
static int LookAt(HANDLE thread, CONTEXT& context, unsigned long long* stack, SIZE_T stackBytes)
{
    context = {};
    context.ContextFlags = CONTEXT_CONTROL;
    int count = 0;
    if (SuspendThread(thread) == (DWORD)-1) return -1;
    if (GetThreadContext(thread, &context))
    {
        MEMORY_BASIC_INFORMATION region = {};
        if (VirtualQuery((const void*)context.Rsp, &region, sizeof(region)) == sizeof(region))
        {
            SIZE_T room = (SIZE_T)((const char*)region.BaseAddress + region.RegionSize - (const char*)context.Rsp);
            SIZE_T bytes = room < stackBytes ? room : stackBytes;
            memcpy(stack, (const void*)context.Rsp, bytes);
            count = (int)(bytes / sizeof(stack[0]));
        }
    }
    ResumeThread(thread);
    return count;
}

// One look's log line, written once the thread runs again: where it is, then the values on its
// stack that point into the game's code (plain hex) or into the mod's ("mod+" and hex).
static void LogLook(const char* head, const CONTEXT& context, const unsigned long long* stack, int count)
{
    char place[300];
    PlaceOf(context.Rip, place, sizeof(place));
    char text[1000];
    int used = snprintf(text, sizeof(text), "%s at %s;", head, place);
    int found = 0;
    for (int i = 0; i < count && found < 24 && used >= 0 && used < (int)sizeof(text) - 32; ++i)
    {
        unsigned long long value = stack[i];
        if (value >= g_image && value < g_image + g_imageSize)
            used += snprintf(text + used, sizeof(text) - used, " %llx", value - g_image);
        else if (value >= g_mod && value < g_mod + g_modSize)
            used += snprintf(text + used, sizeof(text) - used, " mod+%llx", value - g_mod);
        else
            continue;
        ++found;
    }
    Log("%s", text);
}

// Every other thread of the game, looked at once. A stop of many seconds is most likely a wait
// for a lock another thread holds; this shows where each thread is, the holder among them.
static void LookAtAllThreads(DWORD drawing, unsigned long long* stack, SIZE_T stackBytes)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) { Log("STOPWATCH: the game's threads could not be listed."); return; }
    THREADENTRY32 entry = {};
    entry.dwSize = sizeof(entry);
    const DWORD process = GetCurrentProcessId(), self = GetCurrentThreadId();
    int looked = 0;
    for (BOOL more = Thread32First(snapshot, &entry); more && looked < 80; more = Thread32Next(snapshot, &entry))
    {
        if (entry.th32OwnerProcessID != process || entry.th32ThreadID == self || entry.th32ThreadID == drawing) continue;
        HANDLE other = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, entry.th32ThreadID);
        if (!other) continue;
        CONTEXT context;
        int count = LookAt(other, context, stack, stackBytes);
        CloseHandle(other);
        if (count < 0) continue;
        char head[64];
        snprintf(head, sizeof(head), "STOPWATCH: thread %lu", entry.th32ThreadID);
        LogLook(head, context, stack, count);
        ++looked;
    }
    CloseHandle(snapshot);
    Log("STOPWATCH: %d other threads looked at (the drawing thread is %lu).", looked, drawing);
}

static DWORD WINAPI WatchThread(void*)
{
    g_image = (unsigned long long)GetModuleHandleW(nullptr);
    g_imageSize = ImageSize((const char*)g_image);
    HMODULE self = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&WatchThread, &self))
    {
        g_mod = (unsigned long long)self;
        g_modSize = ImageSize((const char*)self);
    }

    static unsigned long long stack[2048]; // 16 KB
    HANDLE thread = nullptr;
    DWORD threadId = 0;
    LONGLONG stopSeen = 0;
    double nextSampleMs = 50.0;
    bool allLooked = false;
    int samplesLeft = 2000;

    for (;;)
    {
        Sleep(5);
        DWORD wanted = g_frameThread;
        LONGLONG last = g_lastFrameTicks;
        if (wanted == 0 || last == 0) continue;
        if (wanted != threadId)
        {
            if (thread) CloseHandle(thread);
            thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, wanted);
            threadId = wanted;
            if (!thread) { Log("STOPWATCH: the drawing thread could not be opened."); continue; }
            Log("STOPWATCH: the drawing thread is %lu.", wanted);
        }
        if (!thread) continue;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double overdueMs = (double)(now.QuadPart - last) / (double)g_ticksPerMs;
        if (last != stopSeen) { stopSeen = last; nextSampleMs = 50.0; allLooked = false; }
        // A stop past 10 s (a hang, not a slow load): the other threads looked at too, once, at 10 s.
        bool lookAtAll = overdueMs >= 10000.0 && !allLooked;
        if ((overdueMs < nextSampleMs && !lookAtAll) || samplesLeft <= 0) continue;
        if (overdueMs >= nextSampleMs) nextSampleMs *= 2.0; // samples at 50, 100, 200, 400 ms and so on into one stall
        --samplesLeft;

        CONTEXT context;
        int count = LookAt(thread, context, stack, sizeof(stack));
        if (count < 0) continue;
        // The thread is running again, so the log may wait for whatever it needs.
        char head[64];
        snprintf(head, sizeof(head), "STOPWATCH: overdue %.0f ms:", overdueMs);
        LogLook(head, context, stack, count);

        if (lookAtAll)
        {
            allLooked = true;
            LookAtAllThreads(threadId, stack, sizeof(stack));
        }
    }
}

void StandInWatchStart()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    g_ticksPerMs = frequency.QuadPart / 1000;

    // MinHook is already initialized by the camera's hooks.
    void* target = (void*)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "CreateFileW");
    MH_STATUS status = target ? MH_CreateHook(target, (LPVOID)HookedCreateFileW, (LPVOID*)&g_realCreateFileW) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (status == MH_OK) status = MH_EnableHook(target);
    HANDLE thread = CreateThread(nullptr, 0, WatchThread, nullptr, 0, nullptr);
    if (thread) CloseHandle(thread);
    Log("STOPWATCH: watching %s; the files %s.", thread ? "for long stops" : "nothing (no thread)", status == MH_OK ? "too" : "not (the hook failed)");
}

void StandInWatchFrame()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    g_frameThread = GetCurrentThreadId();
    g_lastFrameTicks = now.QuadPart;
}
