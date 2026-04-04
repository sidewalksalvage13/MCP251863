#include "state_machine.h"

State_Machine::State_Machine(State* initial)
{
    current_state = initial;
    current_state->enter();
}

State_Machine::~State_Machine() 
{
    delete current_state;
}

void State_Machine::run()
{
    State* new_state = current_state->do_work();
    if (new_state != current_state) 
    {
        change_state(new_state);
    }
}

void State_Machine::change_state(State* new_state)
{
    printf("Exiting state: ");
    current_state->print_name();
    delete current_state;
    current_state = new_state;
    printf("Entering state: ");
    current_state->print_name();
    current_state->enter();
}