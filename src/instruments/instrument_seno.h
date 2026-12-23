#ifndef INSTRUMENT_SENO
#define INSTRUMENT_SENO

#include <vector>
#include <string>
#include "instrument.h"
#include "envelope_adsr.h"

namespace upc {
  class Seno: public Instrument {
    EnvelopeADSR adsr;
    std::vector<float> table;
    float phase, increment, amplitude;
  public:
    explicit Seno(const std::string &parameters = "");
    void command(long cmd, long note, long velocity = 100);
    const std::vector<float> & synthesize();
  };
}

#endif
