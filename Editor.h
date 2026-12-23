#pragma once
#include <BinaryData.h>

// The original Foo YC20 front panel: same artwork, positions and drag behaviour
class Panel : public juce::Component, private juce::Timer {
public:
  explicit Panel(juce::Array<juce::AudioParameterFloat*>& p) : params(p) {
    const int gaps[] = {6,6,20, 6,6,20, 6,6,6,6,6,6,10, 10,10, 6,6,6,10, 0};
    for (int i = 0; i < 3; ++i) area.add({15 + 92 * i, 15, 72, 90});
    for (int i = 0, x = 301; i < 20; ++i) { area.add({x, 15, 40, 95}); x += 40 + gaps[i]; }
    setSize(1280, 200);
    startTimerHz(30);
  }
  static juce::Image load(const juce::String& name) {
    int size = 0;
    auto* data = BinaryData::getNamedResource((name + "_png").toRawUTF8(), size);
    return juce::ImageCache::getFromMemory(data, size);
  }
  void paint(juce::Graphics& g) override {
    const char* colours[] = {"red", "black", "white", "blue"};
    if (licence) { g.drawImageAt(load("license"), 0, 0); return; }
    g.drawImageAt(load("background" + juce::String(colours[colour])), 0, 0);
    for (int i = 0; i < area.size(); ++i) {
      auto r = area[i];
      auto* p = params[i];
      if (i < 3) {
        g.drawImageAt(load("potentiometer"), r.getX(), r.getY());
        auto range = p->getNormalisableRange();
        float turn = (p->get() - range.end) / (range.end - range.start) * (5.0f / 6.0f) + 1.0f / 6.0f;
        float a = juce::MathConstants<float>::twoPi * turn;
        juce::Point<float> c(r.getX() + 36.0f, r.getY() + 42.5f), d(std::cos(a), std::sin(a));
        g.setColour(juce::Colours::black);
        g.drawLine({c + d * 8.0f, c + d * 32.0f}, 2.5f);
      } else {
        juce::String kind = i == 22 ? "green" : (i <= 5 || i == 8 || i == 16 || i == 17) ? "black" : "white";
        int step = juce::jlimit(0, 3, juce::roundToInt(p->get() * 3.0f));
        g.drawImageAt(load(kind + "_" + juce::String(step)), r.getX(), r.getY());
      }
    }
  }
  void mouseDown(const juce::MouseEvent& e) override {
    if (licence) { licence = false; colour = (colour + 1) % 4; repaint(); return; }
    for (int i = 0; i < area.size(); ++i)
      if (area[i].contains(e.getPosition())) {
        drag = i; start = params[i]->get(); params[i]->beginChangeGesture(); return;
      }
    if (e.x >= 1200 && e.y >= 155) { licence = true; repaint(); }
  }
  void mouseDrag(const juce::MouseEvent& e) override {
    if (drag < 0) return;
    // events arrive in unscaled panel pixels
    float move = (float) (e.y - e.getMouseDownY());
    auto range = params[drag]->getNormalisableRange();
    float v = drag < 3 ? start - move / 100.0f : start + move / 47.5f;
    v = juce::jlimit(range.start, range.end, v);
    const bool smooth = drag < 3 || drag == 16 || drag == 17;
    if (drag == 8) v = v < 0.5f ? 0.0f : 1.0f;
    else if (!smooth) v = (float) juce::roundToInt(v * 3.0f) / 3.0f;
    *params[drag] = v;
    repaint();
  }
  void mouseUp(const juce::MouseEvent&) override {
    if (drag >= 0) params[drag]->endChangeGesture();
    drag = -1;
  }
private:
  void timerCallback() override { repaint(); }   // follows DAW automation
  juce::Array<juce::AudioParameterFloat*>& params;
  juce::Array<juce::Rectangle<int>> area;
  int drag = -1, colour = 0;
  float start = 0;
  bool licence = false;
};

class Editor : public juce::AudioProcessorEditor {
public:
  Editor(juce::AudioProcessor& proc, juce::Array<juce::AudioParameterFloat*>& p)
      : AudioProcessorEditor(proc), panel(p) {
    addAndMakeVisible(panel);
    setResizable(true, true);
    setResizeLimits(640, 100, 2560, 400);
    getConstrainer()->setFixedAspectRatio(6.4);
    setSize(1280, 200);
  }
  void resized() override { panel.setTransform(juce::AffineTransform::scale(getWidth() / 1280.0f)); }
private:
  Panel panel;
};
