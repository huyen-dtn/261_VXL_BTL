#include "fsm.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"

void task_system_fsm(void)
{
  fsm_automatic_run();
  fsm_manual_run();
  fsm_tuning_run();
}