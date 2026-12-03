#include"DebugInfo.h"
BOOLEAN detect_guest_deadlock(VcpuDeadlockState* s, ULONG64 exit_reason, ULONG64 guest_rip) {
    // 如果退出原因和 RIP 都与上次完全相同，计数器累加
    if (exit_reason == s->last_exit_reason && guest_rip == s->last_rip) {
        s->same_state_streak++;
    }
    else {
        s->same_state_streak = 0;
        s->last_exit_reason = exit_reason;
        s->last_rip = guest_rip;
    }

    // 阈值判断：例如连续 10000 次相同退出且 RIP 未动，或持续时间超过 2 秒
    if (s->same_state_streak > 100000) {
        return TRUE;
    }
    // 可选的超时兜底判断
    // if (KeQueryInterruptTime() - s->first_seen_timestamp > TIMEOUT_NS) return true;

    return FALSE;
}