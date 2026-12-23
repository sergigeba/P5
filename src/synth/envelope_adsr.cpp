#include <iostream>
#include <algorithm>
#include "envelope_adsr.h"
#include "keyvalue.h"

using namespace std;

namespace upc {
  EnvelopeADSR::EnvelopeADSR(unsigned int samplingRate, float A,
                             float D, float S,
                             float R, float fslope) : 
    rate(samplingRate)  {
    set(S, A, D, R, fslope);
  }

  EnvelopeADSR::EnvelopeADSR(unsigned int samplingRate, const std::string &strParam) : 
    rate(samplingRate) {
    set(); //set default values 
    set(strParam);
  }


  int EnvelopeADSR::set(const std::string &strParam) {
    KeyValue kv(strParam);

    float f;
    if (kv.to_float("ADSR_A", f))  t_attack = f;
    if (kv.to_float("ADSR_D", f))  t_decay = f;
    if (kv.to_float("ADSR_S", f))  a_sustain = f;
    if (kv.to_float("ADSR_R", f))  t_release = f;
    if (kv.to_float("ADSR_FS", f)) factor_slope = f;

    set(a_sustain, t_attack, t_decay, t_release, factor_slope);
    return 0;
  }


  int EnvelopeADSR::set(float S, float A, float D, float R, float fslope) {
    a_sustain = std::max(0.0F, std::min(1.0F, S));
    t_attack = std::max(0.0F, A);
    t_decay = std::max(0.0F, D);
    t_release = std::max(0.0F, R);
    factor_slope = fslope;

    bAttack = bRelease = false;
    
    unsigned int n_attack  = std::max(2U, (unsigned int) (0.5 + t_attack * rate));
    unsigned int n_decay   = std::max(2U, (unsigned int) (0.5 + t_decay * rate));

    n_pressed = n_attack + n_decay;
    n_released = (int) (0.5 + t_release * rate);

    attack.resize(n_pressed);

    unsigned int n;
    for (n = 0; n < n_attack; ++n)
      attack[n] = static_cast<float>(n) / (n_attack - 1);
    for (n = 0; n < n_decay; ++n)
      attack[n_attack + n] = 1.0F - (1.0F - a_sustain) *
          static_cast<float>(n + 1) / n_decay;
    float value;
    n_released = std::max(2U, n_released);
    release.resize(n_released);
    value = 1.0F;
    const float release_step = 1.0F / (n_released - 1);
    for (n=0; n < n_released; ++n) {
      release[n] = value;
      value -= release_step;
    }
    return 0;
  }

  void EnvelopeADSR::start() {
    bAttack = true;
    bRelease = false;
    n_pressed = 0;
  }

  void EnvelopeADSR::stop() {
    if (!bAttack) //Cannot release if not pressed
      return;

    bAttack = false;
    bRelease = true;
    n_released = 0;
  }

  void EnvelopeADSR::end() {
    bAttack = false;
    bRelease = false;
  }

  bool EnvelopeADSR::active() {
    return bAttack || bRelease;
  }

  using namespace std;
  bool EnvelopeADSR::operator()(vector<float> & x) {    
    unsigned int i;
    if (bAttack) {
      for (i = 0; i < x.size(); i++) {
        x[i] *= attack[n_pressed];
        if (n_pressed < attack.size()-1)
          n_pressed++;
      }
      return true;
    } else if (bRelease) {
      float f = 1.0F;
      if (n_pressed > 0) 
	f = attack[n_pressed-1];
      for (i = 0; i < x.size() && n_released < release.size(); i++)
        x[i] *=  f * release[n_released++];
      if (n_released == release.size()) {
        bRelease = false;
        for (; i < x.size(); i++)
          x[i] = 0;
      }
      return true;
    } else {
      x.assign(x.size(), 0);
      return false;
    }
  }
}
