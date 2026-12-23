#include <cmath>
#include <algorithm>
#include "instrument_seno.h"
#include "keyvalue.h"

using namespace std;

namespace upc {
  Seno::Seno(const string &parameters) : adsr(SamplingRate, parameters),
      phase(0.0F), increment(0.0F), amplitude(0.0F) {
    bActive = false;
    KeyValue kv(parameters);
    int size = 256;
    kv.to_int("N", size);
    if (size < 16) size = 16;
    if (size > 65536) size = 65536;
    table.resize(size);
    for (int i = 0; i < size; ++i)
      table[i] = sin(2.0 * M_PI * i / size);
  }

  void Seno::command(long cmd, long note, long velocity) {
    if (cmd == 9) {
      const float frequency = 440.0F * pow(2.0, (note - 69.0) / 12.0);
      increment = table.size() * frequency / SamplingRate;
      phase = 0.0F;
      amplitude = max(0.0F, min(1.0F, velocity / 127.0F));
      bActive = true;
      adsr.start();
    } else if (cmd == 8) {
      adsr.stop();
    } else if (cmd == 0) {
      adsr.end();
      bActive = false;
    }
  }

  const vector<float> & Seno::synthesize() {
    if (!adsr.active() || !bActive) {
      x.assign(x.size(), 0.0F);
      bActive = false;
      return x;
    }
    const float count = static_cast<float>(table.size());
    for (unsigned int i = 0; i < x.size(); ++i) {
      const unsigned int left = static_cast<unsigned int>(phase) % table.size();
      const unsigned int right = (left + 1) % table.size();
      const float fraction = phase - floor(phase);
      x[i] = amplitude * (table[left] + fraction * (table[right] - table[left]));
      phase += increment;
      while (phase >= count) phase -= count;
    }
    if (!adsr(x)) bActive = false;
    return x;
  }
}
