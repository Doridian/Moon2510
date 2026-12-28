// Whether a game that's loaded goes on as the one that was saved (port/harness/savetrial.cpp).
#ifndef MOON_SAVETRIAL_H
#define MOON_SAVETRIAL_H

#include "play/trace.h"

void savetrial_before_tick();
void savetrial_tick(const TickRecord &head, const PlayerRecord *players, const ObjectRecord *objects);

#endif
