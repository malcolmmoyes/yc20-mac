#include <juce_audio_utils/juce_audio_utils.h>
#include <cstring>
#include <cerrno>
#include <foo-yc20.h>
#include <yc20-precalc.h>
#include "Editor.h"

struct Spec { const char* name; float def; };
static const Spec specs[] = {
 {"pitch",0},{"volume",0.1f},{"bass volume",1},{"realism",0},{"depth",0},{"speed",0},
 {"16' b",1},{"8' b",1},{"bass manual",0},
 {"16' i",0.5f},{"8' i",1},{"4' i",1},{"2 2/3' i",0.5f},{"2' i",1},{"1 3/5' i",0},{"1' i",0.5f},
 {"balance",1},{"bright",0},{"16' ii",1},{"8' ii",1},{"4' ii",1},{"2' ii",1},{"percussive",1}};

class Plugin : public juce::AudioProcessor {
public:
  Plugin() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)) {
    int id = 0;
    for (auto& s : specs) {
      float lo = std::strcmp(s.name, "pitch") == 0 ? -1.0f : 0.0f;
      auto* p = new juce::AudioParameterFloat(juce::ParameterID("p" + juce::String(id++), 1), s.name, lo, 1.0f, s.def);
      addParameter(p); params.add(p);
    }
  }
  ~Plugin() override { release(); }
  void prepareToPlay(double rate, int) override {
    release();
    auto* d = createDSP();
    d->init((int) rate);
    yc = std::make_unique<YC20Processor>();
    yc->setDSP(d);
    osc = yc20_precalc_oscillators((float) rate);
    getUserData(d)->osc = osc;
  }
  void releaseResources() override { release(); }
  bool isBusesLayoutSupported(const BusesLayout& l) const override {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
  }
  void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
    juce::ScopedNoDenormals nd;
    buf.clear();
    if (!yc) return;
    for (int i = 0; i < params.size(); ++i)
      *yc->getControl(specs[i].name)->getZone() = params[i]->get();
    int done = 0;
    auto render = [&](int to) {
      if (to <= done) return;
      float* out[2] = { buf.getWritePointer(0) + done, buf.getWritePointer(1) + done };
      yc->getDSP()->compute(to - done, nullptr, out);
      done = to;
    };
    for (const auto meta : midi) {
      render(meta.samplePosition);
      auto m = meta.getMessage();
      if (m.isNoteOnOrOff()) {
        int key = m.getNoteNumber() - 36;
        if (key >= 0 && key < 61) yc->setKey(key, m.isNoteOn() ? 1.0f : 0.0f);
      } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
        for (int k = 0; k < 61; ++k) yc->setKey(k, 0.0f);
      }
    }
    render(buf.getNumSamples());
  }
  juce::AudioProcessorEditor* createEditor() override { return new Editor(*this, params); }
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Foo YC20"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock& mb) override {
    juce::MemoryOutputStream os(mb, false);
    for (auto* p : params) os.writeFloat(p->get());
  }
  void setStateInformation(const void* data, int size) override {
    juce::MemoryInputStream is(data, (size_t) size, false);
    for (auto* p : params) if (!is.isExhausted()) *p = is.readFloat();
  }
private:
  void release() {
    yc.reset();
    if (osc) { yc20_destroy_oscillators(osc); osc = nullptr; }
  }
  std::unique_ptr<YC20Processor> yc;
  yc20_precalc_osc* osc = nullptr;
  juce::Array<juce::AudioParameterFloat*> params;
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Plugin(); }
