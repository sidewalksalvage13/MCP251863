#include "idle.h"

void Idle::print_name()
{
    printf("Idle\n");
}

void Idle::enter()
{
    printf("Idle\n");
}

State* Idle::do_work()
{
    can->read();
    if (can->get_last_reading() >= 5)
    {
        return new Run(can);
    }
    return this;
}