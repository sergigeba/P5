#include <cmath>
#include <algorithm>
#include "instrument_fm.h"
#include "keyvalue.h"

using namespace std;

namespace upc {
  InstrumentFM::InstrumentFM(const string &parameters) : adsr(SamplingRate, parameters),
      carrierPhase(0.0F), modulatorPhase(0.0F), carrierRatio(1.0F),
      modulatorRatio(1.0F), carrierHz(440.0F), modulatorHz(440.0F),
      indexStartSemitones(0.0F), indexEndSemitones(0.0F),
      indexTransitionSamples(1.0F), noteAgeSamples(0), amplitude(0.0F) {
    bActive = false;
    KeyValue kv(parameters);
    kv.to_float("N1", carrierRatio);
    kv.to_float("N2", modulatorRatio);
    kv.to_float("I", indexStartSemitones);
    indexEndSemitones = indexStartSemitones;
    kv.to_float("I2", indexEndSemitones);
    float transitionSeconds = 0.1F;
    kv.to_float("I_T", transitionSeconds);
    indexTransitionSamples = max(1.0F, max(0.0F, transitionSeconds) * SamplingRate);
    carrierRatio = max(0.01F, carrierRatio);
    modulatorRatio = max(0.01F, modulatorRatio);
    indexStartSemitones = max(0.0F, min(48.0F, indexStartSemitones));
    indexEndSemitones = max(0.0F, min(48.0F, indexEndSemitones));
  }

  void InstrumentFM::command(long cmd, long note, long velocity) {
    if (cmd == 9) {
      carrierPhase = modulatorPhase = 0.0F;
      noteAgeSamples = 0;
      amplitude = max(0.0F, min(1.0F, velocity / 127.0F));
      bActive = true;
      adsr.start();
      const float f0 = 440.0F * pow(2.0, (note - 69.0) / 12.0);
      carrierHz = min(0.45F * SamplingRate, f0 * carrierRatio);
      modulatorHz = min(0.45F * SamplingRate, f0 * modulatorRatio);
    } else if (cmd == 8) {
      adsr.stop();
    } else if (cmd == 0) {
      adsr.end();
      bActive = false;
    }
  }

  const vector<float> & InstrumentFM::synthesize() {
    if (!adsr.active() || !bActive) {
      x.assign(x.size(), 0.0F);
      bActive = false;
      return x;
    }
    // I and optional I2 are pitch excursions in semitones. Convert both to
    // Chowning indices (deviation/modulator frequency) and interpolate them.
    const float betaStart = carrierHz * (pow(2.0, indexStartSemitones / 12.0) - 1.0) /
        max(1.0F, modulatorHz);
    const float betaEnd = carrierHz * (pow(2.0, indexEndSemitones / 12.0) - 1.0) /
        max(1.0F, modulatorHz);
    for (unsigned int i = 0; i < x.size(); ++i) {
      const float progress = min(1.0F, noteAgeSamples / indexTransitionSamples);
      const float beta = betaStart + progress * (betaEnd - betaStart);
      x[i] = amplitude * sin(carrierPhase + beta * sin(modulatorPhase));
      carrierPhase += 2.0 * M_PI * carrierHz / SamplingRate;
      modulatorPhase += 2.0 * M_PI * modulatorHz / SamplingRate;
      if (carrierPhase >= 2.0 * M_PI) carrierPhase -= 2.0 * M_PI;
      if (modulatorPhase >= 2.0 * M_PI) modulatorPhase -= 2.0 * M_PI;
      ++noteAgeSamples;
    }
    if (!adsr(x)) bActive = false;
    return x;
  }
}
