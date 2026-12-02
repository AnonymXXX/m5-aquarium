// Behaviour trace for testing (serial "trace 1" / "trace 0", off by default).
// Machine-readable lines, parsed by tools/analyze_trace.py:
//   T <ms> R <reef epoch> <age days> <residents in view> <target slots> <slots used> <visitors in> <food> <night 0-1>
//   T <ms> F <uid> <species> <R|V> <home> <state> <x> <y> <vx> <vy> <tx> <ty> <face> <sat> <appetite> <full> <chasing> <mode> <puff>
//   T <ms> X <kind> <state> <x> <y>                     jellyfish / seahorse / crab / far-<species>
//   E <ms> <uid> <species> <event> [detail]             enter start back settle trip leave gone chase eat full hungry
//                                                       look unlook (viewer) scared <distance> calm (knock)
//                                                       suitor kid mate fry pair kiss bubble fledge; uid 0 = the
//                                                       reef: pair lay hatch fledge <count / home>
//   F line ends with the uid of the resident a mate / young follows (0 = none); role R V S K M F
//   V <ms> <0|1>                                        someone at the glass or not
//   K <ms> <x> <y>                                      a knock on the glass
#pragma once
#include <Arduino.h>

namespace trace {
extern bool on;
}
