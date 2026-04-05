#ifndef STATE_H
#define STATE_H

#include "pico/stdlib.h"
#include "pico/multicore.h"

#include "../drivers/can.h"

enum StateID  { STATE_IDLE = 0, STATE_RUN = 1, NUM_STATES = 2 };
enum Event    { EVENT_NONE = 0, EVENT_THRESHOLD_EXCEEDED = 1, EVENT_THRESHOLD_CLEARED = 2, NUM_EVENTS = 3 };

class State
{
protected:
    Can* can;

public:
    State(Can* c);
    ~State();
    virtual void enter();
    virtual Event do_work();
    virtual void print_name();
};

#endif