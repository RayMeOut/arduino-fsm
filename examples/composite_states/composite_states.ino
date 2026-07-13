// Composite states example.
//
// M3 and M4 are composite states: S1, S2, S3 are nested inside M3 and
// S4, S5 inside M4. The machine starts in M1; S1 and S4 are the initial
// substates of their composite states.
//
//  .-----.  t1   .-----.              t12            .--[M4]-------.
//  | *M1 | ----> | M2  | <---------------------------|             |
//  '-----'       '-----' <----------.        t13     |   .-----.   |
//    ^  |           | t2         t6 |     .--------> |   | *S4 |   |
//    |  |           v               |     |          |   '-----'   |
// t7 |  |  .--[M3]------------------|--------------. | t11 ^ | t10 |
//    |  |  |    .-----.             |              | |     | v     |
//    '--|--|----| *S1 |             |              | |   .-----.   |
//       |  |    '-----'             |              | |   | S5  |   |
//    t8 |  |  t3 | ^ t4             |              | |   '-----'   |
//       |  |     v |                |              | |      ^      |
//       |  |    .-----.    t5    .-----.    t9     | |      |      |
//       '--|--> | S2  | -------> | S3  | ----------|-|------'      | 
//          |    '-----'          '-----'           | '-------------'
//          '---------------------------------------'
//
// t4 is a timed transition and fires by itself after 5 seconds in S2.
// t12 and t13 are transitions of the composite states themselves, so they
// fire from whichever substate is active. All other transitions are
// triggered by typing their number (1, 2, 3, 5, ... 11) into the serial
// monitor. Watch the output to see the enter/exit cascades, e.g. leaving
// S3 via t9 exits S3 and M3, then enters M4 and S5.

#include "Fsm.h"

#define EVENT_T1   1
#define EVENT_T2   2
#define EVENT_T3   3
#define EVENT_T5   5
#define EVENT_T6   6
#define EVENT_T7   7
#define EVENT_T8   8
#define EVENT_T9   9
#define EVENT_T10 10
#define EVENT_T11 11
#define EVENT_T12 12
#define EVENT_T13 13

State state_m1(&on_m1_enter, NULL, &on_m1_exit);
State state_m2(&on_m2_enter, NULL, &on_m2_exit);
State state_m3(&on_m3_enter, NULL, &on_m3_exit);
State state_m4(&on_m4_enter, NULL, &on_m4_exit);
State state_s1(&on_s1_enter, NULL, &on_s1_exit, &state_m3, true);
State state_s2(&on_s2_enter, NULL, &on_s2_exit, &state_m3);
State state_s3(&on_s3_enter, NULL, &on_s3_exit, &state_m3);
State state_s4(&on_s4_enter, NULL, &on_s4_exit, &state_m4, true);
State state_s5(&on_s5_enter, NULL, &on_s5_exit, &state_m4);
Fsm fsm(&state_m1);

// State callback functions
void on_m1_enter() { Serial.println("Entering M1"); }
void on_m1_exit()  { Serial.println("Exiting M1"); }
void on_m2_enter() { Serial.println("Entering M2"); }
void on_m2_exit()  { Serial.println("Exiting M2"); }
void on_m3_enter() { Serial.println("Entering M3"); }
void on_m3_exit()  { Serial.println("Exiting M3"); }
void on_m4_enter() { Serial.println("Entering M4"); }
void on_m4_exit()  { Serial.println("Exiting M4"); }
void on_s1_enter() { Serial.println("Entering S1"); }
void on_s1_exit()  { Serial.println("Exiting S1"); }
void on_s2_enter() { Serial.println("Entering S2"); }
void on_s2_exit()  { Serial.println("Exiting S2"); }
void on_s3_enter() { Serial.println("Entering S3"); }
void on_s3_exit()  { Serial.println("Exiting S3"); }
void on_s4_enter() { Serial.println("Entering S4"); }
void on_s4_exit()  { Serial.println("Exiting S4"); }
void on_s5_enter() { Serial.println("Entering S5"); }
void on_s5_exit()  { Serial.println("Exiting S5"); }

void on_trans_t4()
{
  Serial.println("Timed transition t4 fired");
}

// standard arduino functions
void setup()
{
  Serial.begin(9600);

  fsm.add_transition(&state_m1, &state_m2, EVENT_T1, NULL);
  fsm.add_transition(&state_m2, &state_m3, EVENT_T2, NULL);  // enters at S1
  fsm.add_transition(&state_s1, &state_s2, EVENT_T3, NULL);
  fsm.add_timed_transition(&state_s2, &state_s1, 5000, &on_trans_t4);
  fsm.add_transition(&state_s2, &state_s3, EVENT_T5, NULL);
  fsm.add_transition(&state_s3, &state_m2, EVENT_T6, NULL);  // exits S3 and M3
  fsm.add_transition(&state_s1, &state_m1, EVENT_T7, NULL);  // exits S1 and M3
  fsm.add_transition(&state_m1, &state_s2, EVENT_T8, NULL);  // enters M3 at S2
  fsm.add_transition(&state_s3, &state_s5, EVENT_T9, NULL);  // enters M4 at S5
  fsm.add_transition(&state_s4, &state_s5, EVENT_T10, NULL);
  fsm.add_transition(&state_s5, &state_s4, EVENT_T11, NULL);
  fsm.add_transition(&state_m4, &state_m2, EVENT_T12, NULL); // from S4 or S5
  fsm.add_transition(&state_m3, &state_m4, EVENT_T13, NULL); // from S1, S2 or S3
}

void loop()
{
  fsm.run_machine();

  if (Serial.available())
  {
    int event = Serial.parseInt();
    if (event > 0)
    {
      Serial.print("Triggering event ");
      Serial.println(event);
      fsm.trigger(event);
    }
  }
}
