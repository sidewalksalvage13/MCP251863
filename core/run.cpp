#include "run.h"

void Run::print_name()
{
    printf("Run\n");
}

void Run::enter()
{
    printf("Idle\n");
}

Event Run::do_work()
{
    can->read();
    if (can->get_last_reading() < 5)
    {
        return EVENT_THRESHOLD_CLEARED;
    }
    return EVENT_NONE;
}