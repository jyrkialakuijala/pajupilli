// The two instruments the ambient synthesizer has besides its pads.
#pragma once
#include "../src/calibrate.h"
#include "../src/instrument.h"
namespace pajupilli {
const Instrument& fluteInstrument();
const Instrument& contrabassInstrument();
Calibration fluteCalibration();
}
