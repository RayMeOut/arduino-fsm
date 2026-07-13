// This file is part of arduino-fsm.
//
// arduino-fsm is free software: you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License as published by the Free
// Software Foundation, either version 3 of the License, or (at your option)
// any later version.
//
// arduino-fsm is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License
// for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with arduino-fsm.  If not, see <http://www.gnu.org/licenses/>.

#ifndef FSM_H
#define FSM_H


#if defined(ARDUINO) && ARDUINO >= 100
  #include <Arduino.h>
#else
  #include <WProgram.h>
#endif


// A state becomes a composite state by being named as the parent of other
// states. Exactly one substate of each composite state must be marked as
// its initial substate.
struct State
{
  State(void (*on_enter)(), void (*on_state)(), void (*on_exit)(),
        State* parent = NULL, bool initial = false);
  void (*on_enter)();
  void (*on_state)();
  void (*on_exit)();
  State* parent;
  State* initial;
};


class Fsm
{
public:
  // With outer_first, transitions of composite states take priority over
  // those of their substates on the same event (YAKINDU-style); without,
  // substates take priority (UML-style).
  Fsm(State* initial_state, bool outer_first = true);
  ~Fsm();

  void add_transition(State* state_from, State* state_to, int event,
                      void (*on_transition)());

  int add_timed_transition(State* state_from, State* state_to,
                           unsigned long interval, void (*on_transition)());

  void check_timed_transitions();

  void reset_interval(int timed_transition_id, unsigned long new_interval);
  long time_remaining();

  void restart(State* initial_state);

  State* get_current_state();

  void trigger(int event);
  void run_machine();

private:
  struct Transition
  {
    State* state_from;
    State* state_to;
    int event;
    void (*on_transition)();

  };
  struct TimedTransition
  {
    Transition transition;
    unsigned long start;
    unsigned long interval;
  };

  static Transition create_transition(State* state_from, State* state_to,
                                      int event, void (*on_transition)());
  static State* find_lca(State* a, State* b);

  bool is_active(State* state);
  Transition* find_transition(State* state, int event);
  Transition* find_state_transition(State* state, int event);
  void run_state_handlers(State* state, State* leaf);
  void exit_state(State* state);
  void enter_states(State* limit, State* target);
  void make_transition(Transition* transition);

private:
  State* m_current_state;
  bool m_outer_first;
  Transition* m_transitions;
  int m_num_transitions;

  TimedTransition* m_timed_transitions;
  int m_num_timed_transitions;
  bool m_initialized;
};


#endif
