#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static const juce::StringArray kKeyNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char* kBandNames[nets::kNumEqBands] = { "Low Cut", "Low Shelf", "Low Mid", "Mid", "High Mid", "High Shelf" };

NetTuneProcessor::NetTuneProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NetTune", createLayout())
{
}

APVTS::ParameterLayout NetTuneProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    using F = juce::AudioParameterFloat;
    using B = juce::AudioParameterBool;
    using C = juce::AudioParameterChoice;
    using R = juce::NormalisableRange<float>;
    using A = juce::AudioParameterFloatAttributes;
    auto pct = A().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });
    auto db  = A().withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB"; });
    auto ms  = A().withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? juce::String ("HARD") : juce::String (juce::roundToInt (v)) + " ms"; });
    auto hz  = A().withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + "k" : juce::String (juce::roundToInt (v)) + " Hz"; });
    auto rate= A().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " Hz"; });
    auto st  = A().withStringFromValueFunction ([] (float v, int) { const int s = juce::roundToInt (v); return s == 0 ? juce::String ("0 st") : (s > 0 ? "+" : "") + juce::String (s) + " st"; });
    auto qf  = A().withStringFromValueFunction ([] (float v, int) { return "Q " + juce::String (v, 2); });

    juce::StringArray scales;
    for (int i = 0; i < nets::Scales::count; ++i) scales.add (nets::Scales::name (i));
    const nets::Params d; // defaults

    // Tune
    p.push_back (std::make_unique<B> (juce::ParameterID { "tuneOn", 1 }, "Tune On", true));
    p.push_back (std::make_unique<C> (juce::ParameterID { "key", 1 }, "Key", kKeyNames, 0));
    p.push_back (std::make_unique<C> (juce::ParameterID { "scale", 1 }, "Scale", scales, 0));
    p.push_back (std::make_unique<F> (juce::ParameterID { "retune", 1 }, "Retune Speed", R (0.0f, 200.0f, 0.1f, 0.4f), d.retuneMs, ms));
    p.push_back (std::make_unique<F> (juce::ParameterID { "humanize", 1 }, "Humanize", R (0.0f, 1.0f), d.humanize, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "amount", 1 }, "Tune Amount", R (0.0f, 1.0f), d.tuneAmount, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "pitch", 1 }, "Voice Pitch", R (-12.0f, 12.0f, 1.0f), 0.0f, st));
    // Clean
    p.push_back (std::make_unique<B> (juce::ParameterID { "cleanOn", 1 }, "Clean On", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "isolate", 1 }, "Isolate", R (0.0f, 1.0f), d.isolate, pct));
    // EQ quick
    p.push_back (std::make_unique<B> (juce::ParameterID { "eqOn", 1 }, "EQ On", true));
    p.push_back (std::make_unique<B> (juce::ParameterID { "nt1Fix", 1 }, "NT1 Fix", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "body", 1 }, "Body", R (-6.0f, 6.0f, 0.1f), d.bodyDb, db));
    p.push_back (std::make_unique<F> (juce::ParameterID { "air", 1 }, "Air", R (-6.0f, 10.0f, 0.1f), d.airDb, db));
    // EQ pro
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        const juce::String n = juce::String ("EQ ") + kBandNames[b];
        const float lo = b == 0 ? 20.0f : 30.0f, hi = b == 0 ? 600.0f : 18000.0f;
        p.push_back (std::make_unique<B> (juce::ParameterID { eqId (b, "On"), 1 }, n + " On", d.eqBandOn[b]));
        p.push_back (std::make_unique<F> (juce::ParameterID { eqId (b, "Freq"), 1 }, n + " Freq", R (lo, hi, 0.1f, 0.25f), d.eqFreq[b], hz));
        p.push_back (std::make_unique<F> (juce::ParameterID { eqId (b, "Gain"), 1 }, n + " Gain", R (-18.0f, 18.0f, 0.1f), 0.0f, db));
        p.push_back (std::make_unique<F> (juce::ParameterID { eqId (b, "Q"), 1 }, n + " Q", R (0.2f, 10.0f, 0.01f, 0.4f), d.eqQ[b], qf));
    }
    // Comp
    p.push_back (std::make_unique<B> (juce::ParameterID { "compOn", 1 }, "Comp On", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "comp", 1 }, "Compress", R (0.0f, 1.0f), d.comp, pct));
    // Enhance
    p.push_back (std::make_unique<B> (juce::ParameterID { "enhanceOn", 1 }, "Enhance On", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "enhance", 1 }, "Enhance", R (0.0f, 1.0f), d.enhance, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "grit", 1 }, "Grit", R (0.0f, 1.0f), d.grit, pct));
    // Soothe
    p.push_back (std::make_unique<B> (juce::ParameterID { "sootheOn", 1 }, "Soothe On", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "soothe", 1 }, "Soothe", R (0.0f, 1.0f), d.soothe, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "deess", 1 }, "De-Ess", R (0.0f, 1.0f), d.deess, pct));
    // FX
    p.push_back (std::make_unique<B> (juce::ParameterID { "fxOn", 1 }, "FX On", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "chorus", 1 }, "Chorus", R (0.0f, 1.0f), d.chorus, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "chorusRate", 1 }, "Chorus Rate", R (0.1f, 4.0f, 0.01f, 0.5f), d.chorusRate, rate));
    p.push_back (std::make_unique<F> (juce::ParameterID { "flange", 1 }, "Flange", R (0.0f, 1.0f), d.flange, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "flangeRate", 1 }, "Flange Rate", R (0.05f, 3.0f, 0.01f, 0.5f), d.flangeRate, rate));
    p.push_back (std::make_unique<F> (juce::ParameterID { "flangeFb", 1 }, "Flange Feedback", R (0.0f, 0.9f), d.flangeFb, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "space", 1 }, "Space", R (0.0f, 1.0f), d.space, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "spaceSize", 1 }, "Space Size", R (0.0f, 1.0f), d.spaceSize, pct));
    // Width / Out
    p.push_back (std::make_unique<B> (juce::ParameterID { "widthOn", 1 }, "Width On", true));
    p.push_back (std::make_unique<F> (juce::ParameterID { "width", 1 }, "Width", R (0.0f, 2.0f), d.width, pct));
    p.push_back (std::make_unique<F> (juce::ParameterID { "output", 1 }, "Output", R (-18.0f, 12.0f, 0.1f), d.outputDb, db));

    return { p.begin(), p.end() };
}

const juce::String NetTuneProcessor::getProgramName (int index)
{
    const auto& list = netPresets();
    return juce::isPositiveAndBelow (index, (int) list.size()) ? juce::String (list[(size_t) index].name) : juce::String();
}

void NetTuneProcessor::applyPreset (int index)
{
    const auto& list = netPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    currentPreset = index;
    const nets::Params& pr = list[(size_t) index].p;

    auto set = [this] (const juce::String& id, float plain)
    {
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
            prm->endChangeGesture();
        }
    };
    set ("retune", pr.retuneMs); set ("humanize", pr.humanize); set ("amount", pr.tuneAmount); set ("pitch", pr.pitchSemis);
    set ("isolate", pr.isolate); set ("nt1Fix", pr.nt1Fix ? 1.0f : 0.0f);
    set ("body", pr.bodyDb); set ("air", pr.airDb);
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        set (eqId (b, "On"), pr.eqBandOn[b] ? 1.0f : 0.0f);
        set (eqId (b, "Freq"), pr.eqFreq[b]);
        set (eqId (b, "Gain"), pr.eqGain[b]);
        set (eqId (b, "Q"), pr.eqQ[b]);
    }
    set ("comp", pr.comp); set ("enhance", pr.enhance); set ("grit", pr.grit);
    set ("soothe", pr.soothe); set ("deess", pr.deess);
    set ("chorus", pr.chorus); set ("chorusRate", pr.chorusRate);
    set ("flange", pr.flange); set ("flangeRate", pr.flangeRate); set ("flangeFb", pr.flangeFb);
    set ("space", pr.space); set ("spaceSize", pr.spaceSize);
    set ("width", pr.width); set ("output", pr.outputDb);
    for (auto* id : { "tuneOn", "cleanOn", "eqOn", "compOn", "enhanceOn", "sootheOn", "fxOn", "widthOn" })
        set (id, 1.0f);
}

bool NetTuneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void NetTuneProcessor::prepareToPlay (double sampleRate, int)
{
    sampleRateUsed = sampleRate;
    engine.prepare (sampleRate);
    engine.setParams (readParams());
    setLatencySamples (0); // zero latency - no look-ahead anywhere in the chain
}

nets::Params NetTuneProcessor::readParams() const
{
    nets::Params p;
    p.tuneOn = get ("tuneOn") > 0.5f;
    p.key = (int) get ("key");
    p.scale = (int) get ("scale");
    p.retuneMs = get ("retune");
    p.humanize = get ("humanize");
    p.tuneAmount = get ("amount");
    p.pitchSemis = std::round (get ("pitch"));
    p.cleanOn = get ("cleanOn") > 0.5f;
    p.isolate = get ("isolate");
    p.eqOn = get ("eqOn") > 0.5f;
    p.nt1Fix = get ("nt1Fix") > 0.5f;
    p.bodyDb = get ("body");
    p.airDb = get ("air");
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        p.eqBandOn[b] = get (eqId (b, "On")) > 0.5f;
        p.eqFreq[b] = get (eqId (b, "Freq"));
        p.eqGain[b] = get (eqId (b, "Gain"));
        p.eqQ[b] = get (eqId (b, "Q"));
    }
    p.compOn = get ("compOn") > 0.5f;
    p.comp = get ("comp");
    p.enhanceOn = get ("enhanceOn") > 0.5f;
    p.enhance = get ("enhance");
    p.grit = get ("grit");
    p.sootheOn = get ("sootheOn") > 0.5f;
    p.soothe = get ("soothe");
    p.deess = get ("deess");
    p.fxOn = get ("fxOn") > 0.5f;
    p.chorus = get ("chorus");
    p.chorusRate = get ("chorusRate");
    p.flange = get ("flange");
    p.flangeRate = get ("flangeRate");
    p.flangeFb = get ("flangeFb");
    p.space = get ("space");
    p.spaceSize = get ("spaceSize");
    p.widthOn = get ("widthOn") > 0.5f;
    p.width = get ("width");
    p.outputDb = get ("output");
    return p;
}

void NetTuneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    if (inCh == 1 && outCh > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    engine.setParams (readParams());
    float* l = buffer.getWritePointer (0);
    float* r = outCh > 1 ? buffer.getWritePointer (1) : nullptr;
    engine.process (l, r, n);

    // analyzer feed
    int w = anaWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        anaBuf[(size_t) w] = r != nullptr ? 0.5f * (l[i] + r[i]) : l[i];
        w = (w + 1) & (anaSize - 1);
    }
    anaWrite.store (w, std::memory_order_release);

    meterOut.store (buffer.getMagnitude (0, n));
    meterHz.store (engine.getDetectedHz());
    meterCents.store (engine.getCorrectionCents());
    meterShift.store (engine.getShiftSemis());
    meterNote.store (engine.getTargetNote());
    meterGr.store (engine.getCompGrDb());
}

void NetTuneProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void NetTuneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = (int) tree.getProperty ("preset", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* NetTuneProcessor::createEditor() { return new NetTuneEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NetTuneProcessor(); }
