#ifndef STATE_H
#define STATE_H

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "run.h"
#include "idle.h"

#include "../drivers/can.h"

class State
{
protected:
    Can* can;

public:
    State(Can* c);
    ~State();
    virtual void enter();
    virtual State* do_work();
    virtual void print_name();
};

#endif