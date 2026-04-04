#include "state.h"

void State::print_name()
{
    printf("Unknown State\n");
}

State::State(Can* c)
{
    can = c;
}

State::~State()
{}

void State::enter()
{}

State* State::do_work()
{
    return this;
}