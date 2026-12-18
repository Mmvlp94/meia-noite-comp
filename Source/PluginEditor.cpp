#include "PluginEditor.h"

using namespace mn::colours;

static juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

// ---------------- Medidor ----------------
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (track.withAlpha (0.7f));
    g.fillRoundedRectangle (r, 3.f);

    float frac;
    if (kind == Kind::Level)
    {
        frac = juce::jlimit (0.f, 1.f, (value + 60.f) / 60.f);
        auto bar = r.withTop (r.getBottom() - r.getHeight() * frac);
        juce::ColourGradient grad (gold.darker (0.3f), 0, r.getBottom(), gold, 0, r.getY() + r.getHeight() * 0.1f, false);
        if (value > -0.5f) grad = juce::ColourGradient (cream, 0, 0, cream, 0, 1, false); // perto de clipar
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar, 3.f);
    }
    else
    {
        frac = juce::jlimit (0.f, 1.f, value / 24.f);
        auto bar = r.withHeight (r.getHeight() * frac);
        g.setColour (cream.withAlpha (0.85f));
        g.fillRoundedRectangle (bar, 3.f);
    }

    // marcas da escala
    g.setColour (dark.withAlpha (0.55f));
    for (int i = 1; i < 6; ++i)
        g.fillRect (r.getX(), r.getY() + r.getHeight() * i / 6.f, r.getWidth(), 1.f);
}

// ---------------- Editor ----------------
MeiaNoiteCompEditor::Knob* MeiaNoiteCompEditor::addKnob (const juce::String& id, const juce::String& caption)
{
    auto k = std::make_unique<Knob>();
    mn::setupKnob (k->slider);
    k->caption = caption;
    addAndMakeVisible (k->slider);
    k->att = std::make_unique<SA> (proc.apvts, id, k->slider);
    auto* raw = k.get();
    knobs.push_back (std::move (k));
    return raw;
}

MeiaNoiteCompEditor::MeiaNoiteCompEditor (MeiaNoiteCompProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);

    thr     = addKnob ("threshold", "THRESHOLD");
    ratio   = addKnob ("ratio", "RATIO");
    knee    = addKnob ("knee", "KNEE");
    attack  = addKnob ("attack", "ATTACK");
    release = addKnob ("release", "RELEASE");
    output  = addKnob ("output", "OUTPUT");

    // Arcos: threshold em 0 dB nao comprime -> arco sai do 0 (lado direito).
    // Ratio 1:1, knee 0, attack/release: neutro no minimo (automatico). Output e bipolar (automatico).
    mn::setArcOrigin (thr->slider, 0.0);
    thr->slider.setDoubleClickReturnValue (true, -18.0);
    ratio->slider.setDoubleClickReturnValue (true, 4.0);
    output->slider.setDoubleClickReturnValue (true, 0.0);

    addAndMakeVisible (autoMakeup);
    autoAtt = std::make_unique<BA> (proc.apvts, "auto_makeup", autoMakeup);

    for (auto* m : { &inMeter, &grMeter, &outMeter }) addAndMakeVisible (*m);

    pComp.title = utf8 ("COMPRESS\xc3\x83O");
    pOut.title  = utf8 ("SA\xc3\x8d" "DA");

    setSize (1090, 350);
    startTimerHz (30);
}

MeiaNoiteCompEditor::~MeiaNoiteCompEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MeiaNoiteCompEditor::timerCallback()
{
    // pega o pico desde a ultima leitura e aplica balistica (sobe rapido, desce ~24 dB/s)
    const float in = proc.meterIn.exchange (-100.f);
    const float out = proc.meterOut.exchange (-100.f);
    const float gr = proc.meterGr.exchange (0.f);
    const float fall = 24.f / 30.f;
    inDisp  = in  > inDisp  ? in  : juce::jmax (in,  inDisp - fall);
    outDisp = out > outDisp ? out : juce::jmax (out, outDisp - fall);
    grDisp  = gr  > grDisp  ? gr  : juce::jmax (gr,  grDisp - fall);
    inMeter.setValue (inDisp);
    outMeter.setValue (outDisp);
    grMeter.setValue (grDisp);
    repaint (grReadout);
}

void MeiaNoiteCompEditor::paint (juce::Graphics& g)
{
    mn::drawBackground (g, getLocalBounds());
    mn::drawHeader (g, getLocalBounds().removeFromTop (78), "MEIA NOITE COMP", "v1.0");

    for (auto* p : { &pComp, &pTime, &pOut, &pMeters })
    {
        mn::drawPanel (g, p->area.toFloat());
        g.setColour (gold);
        g.setFont (mn::title (20.f).withExtraKerningFactor (0.06f));
        g.drawText (p->title, p->area.getX(), p->area.getY() + 10, p->area.getWidth(), 22, juce::Justification::centred);
    }
    for (auto& k : knobs)
        mn::drawCaption (g, k->captionArea, k->caption);

    // legendas dos medidores
    for (auto* m : { &inMeter, &grMeter, &outMeter })
    {
        const auto b = m->getBounds();
        mn::drawCaption (g, { b.getX() - 10, b.getBottom() + 6, b.getWidth() + 20, 14 },
                         m == &inMeter ? "IN" : m == &grMeter ? "GR" : "OUT");
    }
    // escala ao lado do GR
    g.setFont (mn::body (9.5f));
    g.setColour (cream.withAlpha (0.4f));
    const auto gb = grMeter.getBounds();
    for (int i = 0; i <= 6; ++i)
    {
        const int y = gb.getY() + gb.getHeight() * i / 6;
        g.drawText (juce::String (i * 4), gb.getRight() + 4, y - 6, 22, 12, juce::Justification::left);
    }

    // leitura numerica da reducao
    g.setColour (cream);
    g.setFont (mn::bodySemi (15.f));
    g.drawText (grDisp > 0.05f ? "-" + juce::String (grDisp, 1) + " dB" : juce::String ("0.0 dB"), grReadout, juce::Justification::centred);
}

void MeiaNoiteCompEditor::resized()
{
    auto r = getLocalBounds().reduced (28, 0);
    r.removeFromTop (102);
    r.removeFromBottom (24);

    const int gap = 10;
    pComp.area = r.removeFromLeft (390);  r.removeFromLeft (gap);
    pTime.area = r.removeFromLeft (264);  r.removeFromLeft (gap);
    pOut.area  = r.removeFromLeft (190);  r.removeFromLeft (gap);
    pMeters.area = r;

    auto placeRow = [] (juce::Rectangle<int> area, std::initializer_list<Knob*> ks, int size)
    {
        auto inner = area.reduced (10);
        inner.removeFromTop (36);
        const int cw = inner.getWidth() / (int) ks.size();
        for (auto* k : ks)
        {
            auto cell = inner.removeFromLeft (cw);
            k->captionArea = cell.removeFromTop (16);
            k->slider.setBounds (cell.removeFromTop (size + 8).withSizeKeepingCentre (size, size));
        }
    };
    placeRow (pComp.area, { thr, ratio, knee }, 112);
    placeRow (pTime.area, { attack, release }, 112);
    placeRow (pOut.area,  { output }, 112);

    auto tog = pOut.area.reduced (12);
    autoMakeup.setBounds (tog.removeFromBottom (30).withSizeKeepingCentre (160, 28));

    auto m = pMeters.area.reduced (14);
    m.removeFromTop (36);
    grReadout = m.removeFromBottom (24);
    m.removeFromBottom (26);
    const int mw = 16, spacing = 34;
    const int total = mw * 3 + spacing * 2;
    int x = m.getCentreX() - total / 2;
    for (auto* meter : { &inMeter, &grMeter, &outMeter })
    {
        meter->setBounds (x, m.getY(), mw, m.getHeight());
        x += mw + spacing;
    }
}
