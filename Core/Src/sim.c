#include "sim.h"

#if SIMULATION_MODE

/* Ham ADC değerlerinin hesabı:
 * Sıcaklık (LM35): raw = T * 10 mV * 4095 / 3300  ->  25°C ≈ 310, 62°C ≈ 769, 65°C ≈ 807
 * Duman          : raw = yüzde * 4095 / 100       ->  %10 ≈ 410,  %55 ≈ 2252            */
#define T25   310U
#define T62   769U
#define T65   807U
#define S10   410U
#define S55   2252U
#define OPEN  0U      /* Kopuk kablo: hat 0'a düşer */

typedef struct {
    uint8_t     duration_s;   /* Bu adım kaç saniye sürer              */
    uint16_t    smoke_raw;
    uint16_t    temp_raw;
    bool        press_reset;  /* Adımın ilk saniyesinde butona basılır */
    const char *note;
} SimStep_t;

/* Test senaryosu: projedeki her gereksinimi sırayla gösterir */
static const SimStep_t scenario[] = {
    /* süre  duman  sıcak.  reset  açıklama */
    {  5,    S10,   T25,   false, "Normal operation" },
    {  1,    S10,   T62,   false, "Single temperature spike (must be filtered)" },
    {  2,    S10,   T25,   false, "Back to normal" },
    {  3,    S10,   T65,   false, "Sustained high temperature (ALARM on 3rd sample)" },
    {  2,    S10,   T65,   true,  "Reset while still hot (must be rejected)" },
    {  3,    S10,   T25,   false, "Temperature normal, alarm must stay latched" },
    {  2,    S10,   T25,   true,  "Reset with normal conditions (must be accepted)" },
    {  4,    OPEN,  T25,   false, "Smoke sensor disconnected (FAULT)" },
    {  3,    S10,   T25,   false, "Smoke sensor reconnected (FAULT clears)" },
    {  4,    S55,   T25,   false, "Smoke 55% (ALARM on 3rd sample)" },
    {  3,    S10,   T25,   true,  "Smoke cleared + reset (back to NORMAL)" },
};

#define SCENARIO_LEN  (sizeof(scenario) / sizeof(scenario[0]))

static uint8_t step_idx    = 0;   /* Hangi adımdayız         */
static uint8_t sec_in_step = 0;   /* Adımın kaçıncı saniyesi */

uint16_t Sim_GetSmokeRaw(void) { return scenario[step_idx].smoke_raw; }
uint16_t Sim_GetTempRaw(void)  { return scenario[step_idx].temp_raw;  }

bool Sim_IsResetPressed(void)
{
    return scenario[step_idx].press_reset && (sec_in_step == 0U);
}

const char *Sim_GetNote(void)
{
    return (sec_in_step == 0U) ? scenario[step_idx].note : NULL;
}

void Sim_Advance(void)
{
    sec_in_step++;
    if (sec_in_step >= scenario[step_idx].duration_s) {
        sec_in_step = 0;
        step_idx = (uint8_t)((step_idx + 1U) % SCENARIO_LEN);  /* Sona gelince başa dön */
    }
}

#endif /* SIMULATION_MODE */
