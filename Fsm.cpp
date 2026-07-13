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

#include "Fsm.h"


State::State(void (*on_enter)(), void (*on_state)(), void (*on_exit)(),
             State* parent, bool initial)
: on_enter(on_enter),
  on_state(on_state),
  on_exit(on_exit),
  parent(parent),
  initial(NULL)
{
  if (parent != NULL && initial)
    parent->initial = this;
}


Fsm::Fsm(State* initial_state, bool outer_first)
: m_current_state(initial_state),
  m_outer_first(outer_first),
  m_transitions(NULL),
  m_num_transitions(0),
  m_timed_transitions(NULL),
  m_num_timed_transitions(0),
  m_initialized(false)
{
}


Fsm::~Fsm()
{
  free(m_transitions);
  free(m_timed_transitions);
  m_transitions = NULL;
  m_timed_transitions = NULL;
}


void Fsm::add_transition(State* state_from, State* state_to, int event,
                         void (*on_transition)())
{
  if (state_from == NULL || state_to == NULL)
    return;

  Transition transition = Fsm::create_transition(state_from, state_to, event,
                                               on_transition);
  m_transitions = (Transition*) realloc(m_transitions, (m_num_transitions + 1)
                                                       * sizeof(Transition));
  m_transitions[m_num_transitions] = transition;
  m_num_transitions++;
}


int Fsm::add_timed_transition(State* state_from, State* state_to,
                               unsigned long interval, void (*on_transition)())
{
  if (state_from == NULL || state_to == NULL)
    return -1;

  Transition transition = Fsm::create_transition(state_from, state_to, 0,
                                                 on_transition);

  TimedTransition timed_transition;
  timed_transition.transition = transition;
  timed_transition.start = 0;
  timed_transition.interval = interval;

  m_timed_transitions = (TimedTransition*) realloc(
      m_timed_transitions, (m_num_timed_transitions + 1) * sizeof(TimedTransition));
  m_timed_transitions[m_num_timed_transitions] = timed_transition;
  return m_num_timed_transitions++;
}


Fsm::Transition Fsm::create_transition(State* state_from, State* state_to,
                                       int event, void (*on_transition)())
{
  Transition t;
  t.state_from = state_from;
  t.state_to = state_to;
  t.event = event;
  t.on_transition = on_transition;

  return t;
}

// Returns true if state is the current state or one of the composite
// states enclosing it.
bool Fsm::is_active(State* state)
{
  for (State* s = m_current_state; s != NULL; s = s->parent)
  {
    if (s == state)
      return true;
  }
  return false;
}

// Returns the innermost state enclosing both a and b (one of the two states
// itself if it encloses the other), or NULL if only the machine root does.
State* Fsm::find_lca(State* a, State* b)
{
  for (State* sa = a; sa != NULL; sa = sa->parent)
  {
    for (State* sb = b; sb != NULL; sb = sb->parent)
    {
      if (sa == sb)
        return sa;
    }
  }
  return NULL;
}

Fsm::Transition* Fsm::find_state_transition(State* state, int event)
{
  for (int i = 0; i < m_num_transitions; ++i)
  {
    if (m_transitions[i].state_from == state &&
        m_transitions[i].event == event)
      return &m_transitions[i];
  }
  return NULL;
}

// Finds the transition for the event among the given state and the composite
// states enclosing it, respecting the machine's event priority.
Fsm::Transition* Fsm::find_transition(State* state, int event)
{
  if (state == NULL)
    return NULL;

  Transition* transition;
  if (m_outer_first)
  {
    transition = find_transition(state->parent, event);
    if (transition == NULL)
      transition = find_state_transition(state, event);
  }
  else
  {
    transition = find_state_transition(state, event);
    if (transition == NULL)
      transition = find_transition(state->parent, event);
  }
  return transition;
}

void Fsm::trigger(int event)
{
  if (m_initialized)
  {
    Transition* transition = find_transition(m_current_state, event);
    if (transition != NULL)
      Fsm::make_transition(transition);
  }
}

State* Fsm::get_current_state() {
  return m_current_state;
}

// Returns the ms left until the soonest armed timed transition of the
// current state (or of an enclosing composite state) fires; 0 if it is due
// but not yet processed by run_machine(), -1 if no timed transition is armed.
long Fsm::time_remaining() {
  long val = -1;
  for (int i = 0; i < m_num_timed_transitions; ++i)
  {
    TimedTransition* transition = &m_timed_transitions[i];
    if (is_active(transition->transition.state_from))
    {
      if (transition->start != 0)
      {
        unsigned long now = millis();
        long remaining = (transition->start + transition->interval) - now;
        if (remaining < 0)
          remaining = 0;
        if (val == -1 || remaining < val)
          val = remaining;
      }
    }
  }
  return val;
}

void Fsm::reset_interval(int timed_transition_id, unsigned long new_interval) {
  if (timed_transition_id < 0 || timed_transition_id >= m_num_timed_transitions)
    return;
  m_timed_transitions[timed_transition_id].interval = new_interval;
}

void Fsm::restart(State* initial_state)
{
  m_current_state = initial_state;
  m_initialized = false;
  for (int i = 0; i < m_num_timed_transitions; ++i)
  {
    TimedTransition* transition = &m_timed_transitions[i];
    if (transition->start != 0)
    {
      transition->start = 0;
    }
  }
}

void Fsm::check_timed_transitions()
{
  for (int i = 0; i < m_num_timed_transitions; ++i)
  {
    TimedTransition* transition = &m_timed_transitions[i];
    if (is_active(transition->transition.state_from))
    {
      if (transition->start == 0)
      {
        transition->start = millis();
      }
      else{
        unsigned long now = millis();
        if (now - transition->start >= transition->interval)
        {
          Fsm::make_transition(&(transition->transition));
          transition->start = 0;
        }
      }
    }
  }
}

void Fsm::run_machine()
{
  // first run must exec the "on_enter" handlers down to the initial leaf state
  if (!m_initialized)
  {
    m_initialized = true;
    while (m_current_state->initial != NULL)
      m_current_state = m_current_state->initial;
    Fsm::enter_states(NULL, m_current_state);
  }

  Fsm::run_state_handlers(m_current_state, m_current_state);

  Fsm::check_timed_transitions();
}

// Executes "on_state" of the active states, outermost first. Stops when a
// handler triggers a transition, as the remaining states are no longer
// active then.
void Fsm::run_state_handlers(State* state, State* leaf)
{
  if (state == NULL)
    return;

  run_state_handlers(state->parent, leaf);

  if (m_current_state == leaf && state->on_state != NULL)
    state->on_state();
}

void Fsm::exit_state(State* state)
{
  if (state->on_exit != NULL)
    state->on_exit();
}

// Executes "on_enter" of the states between limit (exclusive) and target
// (inclusive), outermost first. limit must enclose target or be NULL.
void Fsm::enter_states(State* limit, State* target)
{
  if (target == limit)
    return;

  enter_states(limit, target->parent);

  if (target->on_enter != NULL)
    target->on_enter();
}

void Fsm::make_transition(Transition* transition)
{
  // Entering a composite state enters its initial substate.
  State* target = transition->state_to;
  while (target->initial != NULL)
    target = target->initial;

  // States enclosing both sides stay active: handlers only run from the
  // current state up to the common ancestor and back down to the target.
  // A self-transition exits and re-enters its state.
  State* lca;
  if (target == m_current_state)
    lca = target->parent;
  else
    lca = Fsm::find_lca(m_current_state, target);

  // Execute the handlers in the correct order.
  for (State* state = m_current_state; state != lca; state = state->parent)
    Fsm::exit_state(state);

  if (transition->on_transition != NULL)
    transition->on_transition();

  Fsm::enter_states(lca, target);

  m_current_state = target;

  // Initialice all timed transitions from the newly entered states. Timers
  // of states that stayed active keep running.
  unsigned long now = millis();
  for (State* state = m_current_state; state != lca; state = state->parent)
  {
    for (int i = 0; i < m_num_timed_transitions; ++i)
    {
      TimedTransition* ttransition = &m_timed_transitions[i];
      if (ttransition->transition.state_from == state)
        ttransition->start = now;
    }
  }
}
