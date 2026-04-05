#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "state.h"

class State_Machine
{
private:
    StateID current_state_id;
    State** states;

    static constexpr StateID table[NUM_STATES][NUM_EVENTS] = {
        //  EVENT_NONE   EVENT_THRESHOLD_EXCEEDED  EVENT_THRESHOLD_CLEARED
        {  STATE_IDLE,   STATE_RUN,                STATE_IDLE  },  // STATE_IDLE
        {  STATE_RUN,    STATE_RUN,                STATE_IDLE  },  // STATE_RUN
    };

public:
    State_Machine(StateID initial, State* states[NUM_STATES]);
    void run();
    void change_state(StateID new_id);
};

#endif
