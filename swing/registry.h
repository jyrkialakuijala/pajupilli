// The band's instruments, by pajupilli's names (nullptr: not one of them), and the reeds' stored calibrations.
#pragma once
#include "../src/calibrate.h"
#include "../src/instrument.h"
namespace pajupilli {
const Instrument* bandInstrument(const char* name);
Calibration reedCalibration(const Instrument& in);
double levelTrim(const Instrument& inst);
}
