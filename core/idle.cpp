#include "idle.h"

void Idle::print_name()
{
    printf("Idle\n");
}

void Idle::enter()
{
    printf("Idle\n");
}

Event Idle::do_work()
{
    can->read();
    if (can->get_last_reading() >= 5)
    {
        return EVENT_THRESHOLD_EXCEEDED;
    }
    return EVENT_NONE;
}