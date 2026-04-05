#include "state_machine.h"

State_Machine::State_Machine(StateID initial, State* state_list[NUM_STATES])
{
    current_state_id = initial;
    states = state_list;
    states[current_state_id]->enter();
}

void State_Machine::run()
{
    Event event = states[current_state_id]->do_work();
    StateID next_id = table[current_state_id][event];
    if (next_id != current_state_id)
    {
        change_state(next_id);
    }
}

void State_Machine::change_state(StateID new_id)
{
    printf("Exiting state: ");
    states[current_state_id]->print_name();
    current_state_id = new_id;
    printf("Entering state: ");
    states[current_state_id]->print_name();
    states[current_state_id]->enter();
}
