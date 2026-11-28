// State of the stubbed device, set by the simulator script.
#pragma once

#include <stdbool.h>
#include <time.h>

#include "board.h"
#include "net.h"
#include "settings.h"

extern time_t sim_now;
extern net_status_t sim_net;
extern settings_t sim_settings;
extern board_nav_handler_t sim_nav;

// Feeds a payload through the real parser.
bool sim_ingest(const char *topic, const char *json);
