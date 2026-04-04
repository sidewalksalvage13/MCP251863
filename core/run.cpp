#include "run.h"

void Run::print_name()
{
    printf("Run\n");
}

void Run::enter()
{
    printf("Idle\n");
}

State* Run::do_work()
{
    can->read();
    if (can->get_last_reading() < 5)
    {
        return new Idle(can);
    }
    return this;
}