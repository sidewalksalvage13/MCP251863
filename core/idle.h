#ifndef IDLE_H
#define IDLE_H

#include "state.h"
#include "run.h"

class Idle : public State
{
    public:
        using State::State;
        void enter() override;
        State* do_work() override;
        void print_name() override;
};

#endif