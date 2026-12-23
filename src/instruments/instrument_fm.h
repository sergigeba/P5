#ifndef INSTRUMENT_FM
#define INSTRUMENT_FM

#include <string>
#include "instrument.h"
#include "envelope_adsr.h"

namespace upc {
  class InstrumentFM: public Instrument {
    EnvelopeADSR adsr;
    float carrierPhase, modulatorPhase, carrierRatio, modulatorRatio;
    float carrierHz, modulatorHz;
    float indexStartSemitones, indexEndSemitones, indexTransitionSamples;
    unsigned long noteAgeSamples;
    float amplitude;
  public:
    explicit InstrumentFM(const std::string &parameters = "");
    void command(long cmd, long note, long velocity = 100);
    const std::vector<float> & synthesize();
  };
}

#endif
