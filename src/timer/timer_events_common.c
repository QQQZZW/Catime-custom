/**
 * @file timer_events_common.c
 * @brief Small helpers shared by timer event handlers.
 */

#include <wchar.h>

#include "timer_events_internal.h"

void TimerEvents_ForceWindowRedraw(HWND hwnd) {
    InvalidateRect(hwnd, NULL, TRUE);
}

void TimerEvents_RequestWindowRepaint(HWND hwnd) {
    if (CLOCK_IS_DRAGGING) {
        return;
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

BOOL TimerEvents_StartMainTimerForTimeoutAction(HWND hwnd,
                                                const char* actionName) {
    UINT interval = GetTimerInterval();
    if (MainTimer_Start(hwnd, interval)) {
        return TRUE;
    }

    LOG_WARNING("Failed to start main timer for timeout action %s (interval=%u)",
                actionName ? actionName : "unknown", interval);
    return FALSE;
}

static wchar_t* SafeUtf8ToWide(const char* utf8String,
                               wchar_t* buffer,
                               size_t bufferSize) {
    if (!utf8String || !buffer || utf8String[0] == '\0') {
        return NULL;
    }

    return Utf8ToWide(utf8String, buffer, bufferSize) ? buffer : NULL;
}

static HWND s_timeoutSoundWindow = NULL;
static UINT_PTR s_timeoutSoundTimer = 0;

static void CALLBACK StopTimeoutSoundTimer(HWND hwnd, UINT message,
                                            UINT_PTR timerId, DWORD tick) {
    (void)message;
    (void)tick;
    KillTimer(hwnd, timerId);
    if (hwnd == s_timeoutSoundWindow && timerId == s_timeoutSoundTimer) {
        s_timeoutSoundWindow = NULL;
        s_timeoutSoundTimer = 0;
        StopNotificationSound();
        if (CLOCK_TIMEOUT_ACTION == TIMEOUT_ACTION_MESSAGE &&
            countdown_message_shown && !CLOCK_SHOW_CURRENT_TIME &&
            !CLOCK_COUNT_UP && CLOCK_TOTAL_TIME == 0) {
            TimerEvents_ReturnToCurrentTime(hwnd);
        }
    }
}
void TimerEvents_ShowTimeoutNotification(HWND hwnd,
                                         const char* messageUtf8,
                                         BOOL playSound) {
    if (!messageUtf8 || messageUtf8[0] == '\0') {
        if (playSound && CLOCK_TIMEOUT_ACTION == TIMEOUT_ACTION_MESSAGE) {
            TimerEvents_ReturnToCurrentTime(hwnd);
        }
        return;
    }

    wchar_t messageBuffer[MESSAGE_BUFFER_SIZE];
    const wchar_t* messageW = SafeUtf8ToWide(messageUtf8,
                                              messageBuffer,
                                              MESSAGE_BUFFER_SIZE);
    if (messageW) {
        ShowNotification(hwnd, messageW);
    }

    if (playSound && CLOCK_TIMEOUT_ACTION == TIMEOUT_ACTION_MESSAGE) {
        if (s_timeoutSoundTimer && IsWindow(s_timeoutSoundWindow)) {
            KillTimer(s_timeoutSoundWindow, s_timeoutSoundTimer);
        }
        s_timeoutSoundWindow = NULL;
        s_timeoutSoundTimer = 0;
        PlayNotificationSound(hwnd);
        int configuredDuration = g_AppConfig.notification.display.timeout_ms;
        if (configuredDuration <= 0) {
            StopNotificationSound();
            TimerEvents_ReturnToCurrentTime(hwnd);
            return;
        }
        s_timeoutSoundTimer = SetTimer(hwnd, 0xCA71,
                                       (UINT)configuredDuration,
                                       StopTimeoutSoundTimer);
        if (s_timeoutSoundTimer) {
            s_timeoutSoundWindow = hwnd;
        } else {
            StopNotificationSound();
            TimerEvents_ReturnToCurrentTime(hwnd);
        }
    }
}

void TimerEvents_ResetTimerState(int newTotalTime) {
    CLOCK_TOTAL_TIME = newTotalTime;
    countdown_elapsed_time = 0;
}

void TimerEvents_ResetMillisecondAccumulator(void) {
    last_timer_tick = GetTickCount();
    ms_accumulator = 0;
    ResetTimerMilliseconds();
}

/* Keep the public API in this module while the implementation is split. */
void ResetMillisecondAccumulator(void) {
    TimerEvents_ResetMillisecondAccumulator();
}
