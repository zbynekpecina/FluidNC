#pragma once

void enable_core0_WDT();
void disable_core0_WDT();

// Give the task watchdog a long timeout; it still restarts a hung controller.  Call early in
// startup, before anything slow runs on a watched task.
void configure_task_watchdog();
