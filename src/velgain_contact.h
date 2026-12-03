// Written by tools/velcurve.py -emit-winds with the lips' soft contact on (PJ_LIPCONTACT, src/lipcontact.h):
// the brass rows of velgain_data.h for the contact at PJ_BRASS_STEADY's settings, read only while it is on.
#pragma once
#include "velgain_data.h"
namespace pajupilli {
constexpr VelGain kVelGainsContact[] = {
    {"horn", {-22.6, -13.5, -8.7, -5.9, -4.4, -3.5, -2.7, -2.1, -1.3, -0.6, -0.1, 0.2, 0.4, 0.4, 0.1, -0.2}},  // (velcurve.py -emit-winds: a part at one velocity)
    {"muted-trumpet", {-26.7, -17.6, -12.5, -9.4, -7.4, -5.7, -4.2, -2.8, -1.6, -0.6, -0.1, 0.1, 0.1, 0.1, 0.2, 0.4}},  // (velcurve.py -emit-winds: a part at one velocity)
    {"trombone", {-24.6, -15.4, -10.3, -7.4, -5.9, -4.6, -3.4, -2.4, -1.5, -0.6, -0.1, 0.2, 0.3, 0.4, 0.6, 1.2}},  // (velcurve.py -emit-winds: a part at one velocity)
    {"tuba", {-29.2, -19.5, -13.9, -10.1, -7.4, -5.6, -4.4, -3.3, -2.2, -1.1, -0.2, 0.5, 1.1, 1.7, 2.2, 2.6}},  // (velcurve.py -emit-winds: a part at one velocity)
};
// The contact's level against HEAD's (dB, added to the instrument's trim while its contact is on):
// the lips that keep the loud slot whole play louder at every velocity, and -play's level is
// HEAD's (tools/levels.py, gmcompare). Measured as velcurve.py's part_level, the velocity gain on,
// at v96: HEAD's level less the contact's (brass/num/gmlevel.py).
struct LevelContact { const char* name; float db; };
constexpr LevelContact kLevelContact[] = {
    {"horn", -2.72f}, {"muted-trumpet", -0.55f}, {"trombone", -6.64f}, {"tuba", -4.85f},
};
}  // namespace pajupilli
