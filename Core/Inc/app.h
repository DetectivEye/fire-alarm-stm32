#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include "alarm.h"

void          App_Init(void);
SystemState_t App_Tick(bool reset_button);

#endif /* APP_H */
