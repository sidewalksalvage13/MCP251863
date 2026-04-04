#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "state.h"
#include "run.h"
#include "idle.h"

class State_Machine
{
private:
    State* current_state;

public:
    State_Machine(State* initial);
    ~State_Machine();
    void run();
    void change_state(State* new_state);
};

#endif