#ifndef SIM_H
#define SIM_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>     /* NULL için */
#include "config.h"

#if SIMULATION_MODE

uint16_t    Sim_GetSmokeRaw(void);     /* Bu saniyenin duman ADC değeri      */
uint16_t    Sim_GetTempRaw(void);      /* Bu saniyenin sıcaklık ADC değeri   */
bool        Sim_IsResetPressed(void);  /* Bu saniye butona basıldı mı?       */
const char *Sim_GetNote(void);         /* Yeni senaryo adımı başladıysa açıklaması, yoksa NULL */
void        Sim_Advance(void);         /* Bir sonraki saniyeye geç           */

#endif /* SIMULATION_MODE */
#endif /* SIM_H */
