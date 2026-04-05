#ifndef RUN_H
#define RUN_H

#include "state.h"

class Run : public State
{
    public:
        using State::State;
        void enter() override;
        Event do_work() override;
        void print_name() override;
};

#endif
