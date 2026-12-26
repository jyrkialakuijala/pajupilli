// The instruments the beatbox has, by pajupilli's names (nullptr: not one of them).
#pragma once
#include "../src/instrument.h"
namespace pajupilli {
const Instrument* toyInstrument(const char* name);
double levelTrim(const Instrument& inst);
}
