#include "alarm.h"
#include "config.h"

static uint8_t       smoke_cnt     = 0;      /* Duman: art arda aşım sayısı    */
static uint8_t       temp_cnt      = 0;      /* Sıcaklık: art arda aşım sayısı */
static bool          alarm_latched = false;  /* Alarm mandallandı mı?          */
static SystemState_t state         = SYS_STATE_NORMAL;

/* Sensör sağlamsa ve eşik aşıldıysa true.
 * Arızalı sensörün değerine güvenilmez, aşım sayılmaz. */
static bool SmokeAbove(const SensorData_t *d)
{
    return !d->smoke_fault && (d->smoke_pct > SMOKE_ALARM_THRESHOLD_PCT);
}

static bool TempAbove(const SensorData_t *d)
{
    return !d->temp_fault && (d->temp_x10 > TEMP_ALARM_THRESHOLD_X10);
}

/* Aşım varsa sayacı artır (en fazla ALARM_CONFIRM_COUNT), yoksa sıfırla */
static void UpdateCounter(uint8_t *cnt, bool above)
{
    if (above) {
        if (*cnt < ALARM_CONFIRM_COUNT) {
            (*cnt)++;
        }
    } else {
        *cnt = 0;
    }
}

static bool AnyFault(const SensorData_t *d)
{
    return d->smoke_fault || d->temp_fault;
}

SystemState_t Alarm_Update(const SensorData_t *d)
{
    /* 1. Sayaçları güncelle */
    UpdateCounter(&smoke_cnt, SmokeAbove(d));
    UpdateCounter(&temp_cnt,  TempAbove(d));

    /* 2. Herhangi biri art arda N kez aştıysa alarmı mandalla */
    if ((smoke_cnt >= ALARM_CONFIRM_COUNT) || (temp_cnt >= ALARM_CONFIRM_COUNT)) {
        alarm_latched = true;
    }

    /* 3. Durumu belirle: öncelik ALARM > FAULT > NORMAL */
    if (alarm_latched) {
        state = SYS_STATE_ALARM;
    } else if (AnyFault(d)) {
        state = SYS_STATE_FAULT;
    } else {
        state = SYS_STATE_NORMAL;
    }

    return state;
}

ResetResult_t Alarm_RequestReset(const SensorData_t *d)
{
    if (!alarm_latched) {
        return RESET_NOT_IN_ALARM;
    }

    /* Koşul hâlâ devam ediyorsa reset reddedilir */
    if (SmokeAbove(d) || TempAbove(d)) {
        return RESET_REJECTED;
    }

    alarm_latched = false;
    smoke_cnt = 0;
    temp_cnt  = 0;
    state = AnyFault(d) ? SYS_STATE_FAULT : SYS_STATE_NORMAL;
    return RESET_ACCEPTED;
}

SystemState_t Alarm_GetState(void)
{
    return state;
}

const char *Alarm_StateToString(SystemState_t s)
{
    switch (s) {
    case SYS_STATE_NORMAL: return "NORMAL";
    case SYS_STATE_ALARM:  return "ALARM";
    case SYS_STATE_FAULT:  return "FAULT";
    default:               return "UNKNOWN";
    }
}

const char *Alarm_ResetResultToString(ResetResult_t r)
{
    switch (r) {
    case RESET_ACCEPTED:     return "accepted";
    case RESET_REJECTED:     return "rejected (alarm condition still active)";
    case RESET_NOT_IN_ALARM: return "ignored (not in alarm)";
    default:                 return "unknown";
    }
}
