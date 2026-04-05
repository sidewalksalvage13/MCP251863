#ifndef RUN_H
#define RUN_H

#include "state.h"
#include "idle.h"

class Run : public State
{
    public:
        using State::State;
        void enter() override;
        State* do_work() override;
        void print_name() override;
};

#endif