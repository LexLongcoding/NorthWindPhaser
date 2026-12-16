#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace nwp;

NorthWindPhaserProcessor::NorthWindPhaserProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NorthWindPhaser", createLayout())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pMode = raw (ID::mode);           pDensity = raw (ID::density);       pIntensity = raw (ID::intensity);
    pRate = raw (ID::rate);           pSync = raw (ID::sync);             pDivision = raw (ID::division);
    pDepth = raw (ID::depth);         pCenter = raw (ID::center);         pFeedback = raw (ID::feedback);
    pStereo = raw (ID::stereo);       pMix = raw (ID::mix);               pEnvSens = raw (ID::envSens);
    pEnvSpeed = raw (ID::envSpeed);   pSteps = raw (ID::steps);           pGlide = raw (ID::glide);
    pNoiseColor = raw (ID::noiseColor); pNoiseLevel = raw (ID::noiseLevel); pNoiseGust = raw (ID::noiseGust);
    pNoiseFollow = raw (ID::noiseFollow); pNoisePre = raw (ID::noisePre); pOutput = raw (ID::output);

    rescanUserPresets();
    // The host reads the program count once, so reserve room for presets saved later in this session.
    userSlots = userPresets.size() + 16;
    loadedValues = valuesForPreset (0);
}

bool NorthWindPhaserProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void NorthWindPhaserProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto* s : { &mixSm, &outSm, &noiseSm, &fbSm, &centerSm, &depthSm })
        s->reset (sampleRate, 0.05);

    noiseFollower.setTimes (sampleRate, 5.0f, 250.0f);
    resetState();
}

void NorthWindPhaserProcessor::resetState()
{
    uint32_t seed = 0xA5A5F00Du;
    for (auto& c : channels)
    {
        c.chain.reset();
        c.noise.reset (seed);
        c.windFilter.reset();
        c.lastWet = 0.0f;
        c.stepSmoothed = 0.5f;
        seed = seed * 1664525u + 1013904223u;
    }
    gust.reset();
    envFollower.env = 0.0f;
    noiseFollower.env = 0.0f;
    lfoPhase = 0.0;
    firstBlock = true;
    lastStages = -1;
}

float NorthWindPhaserProcessor::sweepToFrequency (float sweep, float center, float depthOctaves) const noexcept
{
    return center * std::exp2 ((sweep - 0.5f) * depthOctaves);
}

void NorthWindPhaserProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
    if (numCh == 0 || numSamples == 0)
        return;

    // ---- read parameters ---------------------------------------------------
    const int   mode      = juce::jlimit (0, (int) numModes - 1, (int) pMode->load());
    const int   stages    = stagesForMode (mode, (int) pDensity->load());
    const float intensity = pIntensity->load();
    const bool  sync      = pSync->load() > 0.5f;
    const int   steps     = juce::jlimit (2, 16, (int) pSteps->load());
    const float stereo01  = pStereo->load() / 180.0f;
    const int   color     = juce::jlimit (0, 2, (int) pNoiseColor->load());
    const float gustAmt   = pNoiseGust->load();
    const float follow    = pNoiseFollow->load();
    const bool  noisePre  = pNoisePre->load() > 0.5f;
    const float glide     = pGlide->load();

    const float macro    = 0.25f + 0.75f * intensity;
    const float effDepth = pDepth->load() * macro;
    const float fbParam  = pFeedback->load();

    float effFb;
    if (mode == feedbackMode)
    {
        const float sign = fbParam < 0.0f ? -1.0f : 1.0f;
        effFb = sign * (0.55f + 0.42f * std::abs (fbParam)) * (0.6f + 0.4f * intensity);
    }
    else
    {
        effFb = fbParam * 0.72f * (0.35f + 0.65f * intensity);
    }

    static constexpr float spreadForMode[numModes] { 0.0f, 0.0f, 0.25f, 1.2f, 0.0f, 0.0f, 0.0f };
    const float spread = spreadForMode[mode];

    mixSm.setTargetValue (pMix->load());
    outSm.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    const float lvl = pNoiseLevel->load();
    noiseSm.setTargetValue (lvl * lvl * 0.6f);
    fbSm.setTargetValue (effFb);
    centerSm.setTargetValue (pCenter->load());
    depthSm.setTargetValue (effDepth * 6.0f);   // up to +/- 3 octaves

    {
        const float speed = pEnvSpeed->load();
        envFollower.setTimes (sr, juce::jmap (speed, 60.0f, 1.0f), juce::jmap (speed, 900.0f, 40.0f));
    }
    const float envSens = pEnvSens->load();
    const float envScale = 1.0f + 40.0f * envSens * envSens;

    // ---- timing / tempo sync -------------------------------------------------
    double bpm = 120.0;
    bool playing = false;
    double ppq = 0.0;
    bool hasPpq = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            playing = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) { ppq = *p; hasPpq = true; }
        }
    }

    double cycleHz;
    bool hostLocked = false;
    if (sync)
    {
        const double divBeats  = divisionBeats ((int) pDivision->load());
        const double cycleBeats = (mode == stepMode) ? divBeats * steps : divBeats;
        cycleHz = bpm / 60.0 / cycleBeats;
        if (playing && hasPpq)
        {
            lfoPhase = std::fmod (ppq / cycleBeats, 1.0);
            if (lfoPhase < 0.0) lfoPhase += 1.0;
            hostLocked = true;
        }
    }
    else
    {
        const double r = pRate->load();
        cycleHz = (mode == stepMode) ? (r * 2.0) / steps : r;   // step mode: rate knob = steps/sec / 2
    }

    const double stepDurSec = 1.0 / (cycleHz * steps);

    // ---- stage count change: clear the chain to avoid stale state ----------
    const bool snap = firstBlock || stages != lastStages;
    if (stages != lastStages)
        for (auto& c : channels) { c.chain.reset(); c.lastWet = 0.0f; }
    lastStages = stages;
    lastMode = mode;
    firstBlock = false;

    // ---- main loop, processed in short chunks for coefficient updates -------
    constexpr int chunk = 32;
    float targets[maxStages];
    float peak = 0.0f, windAbs = 0.0f;
    float sweepPublished = 0.5f, cornerPublished = 700.0f;

    for (int start = 0; start < numSamples; start += chunk)
    {
        const int n = juce::jmin (chunk, numSamples - start);

        // advance modulation phase
        lfoPhase += cycleHz * n / sr;
        lfoPhase -= std::floor (lfoPhase);

        const float center  = centerSm.skip (n);
        const float octaves = depthSm.skip (n);
        const float env     = envFollower.env;

        float sweep[2];
        for (int ch = 0; ch < numCh; ++ch)
        {
            double ph = lfoPhase + (ch == 1 ? stereo01 * 0.5 : 0.0);
            ph -= std::floor (ph);

            switch (mode)
            {
                case envelopeMode:
                {
                    const float e = 1.0f - std::exp (-env * envScale * 2.0f);
                    sweep[ch] = (ch == 1) ? std::pow (e, 1.0f + stereo01 * 1.5f) : e;
                    break;
                }
                case stepMode:
                {
                    const int idx = (int) (ph * steps) % steps;
                    const float target = stepPatternValue (idx);
                    const float tau = juce::jmax (0.002f, glide * (float) stepDurSec * 0.6f);
                    const float k = 1.0f - std::exp (-(float) n / (tau * (float) sr));
                    auto& sm = channels[(size_t) ch].stepSmoothed;
                    sm += (target - sm) * k;
                    sweep[ch] = sm;
                    if (ch == 0) telemetry.step.store (idx, std::memory_order_relaxed);
                    break;
                }
                default:
                    sweep[ch] = 0.5f + 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * ph);
                    break;
            }

            const float fc = sweepToFrequency (sweep[ch], center, octaves);
            for (int s = 0; s < stages; ++s)
            {
                const float offs = stages > 1 ? spread * ((float) s / (float) (stages - 1) - 0.5f) : 0.0f;
                const float f = juce::jlimit (20.0f, (float) sr * 0.45f, fc * std::exp2 (offs));
                targets[s] = allpassCoef (f, (float) sr);
            }
            channels[(size_t) ch].chain.setTargets (targets, stages, n, snap && start == 0);

            if (ch == 0) { sweepPublished = sweep[0]; cornerPublished = fc; }
        }

        // wind voicing for this chunk (shared gust so both sides blow together)
        const float gustNow = gust.value;
        const float whistleHz = 260.0f * std::exp2 (gustNow * 3.2f);
        const float q = 1.0f / (1.2f + 4.5f * gustAmt);                      // damping
        const float ampGust = (1.0f - gustAmt) + gustAmt * (0.08f + 0.92f * gustNow * gustNow);
        const float bandBlend = gustAmt * 0.85f;
        const float bandComp = 1.6f * std::sqrt (1.0f / q);
        float fw[2];
        for (int ch = 0; ch < 2; ++ch)
            fw[ch] = 2.0f * std::sin (juce::MathConstants<float>::pi
                                      * juce::jmin (whistleHz * (ch == 0 ? 1.0f : 1.07f), (float) sr * 0.2f) / (float) sr);

        for (int i = 0; i < n; ++i)
        {
            const int idx = start + i;
            const float mix  = mixSm.getNextValue();
            const float outG = outSm.getNextValue();
            const float nLev = noiseSm.getNextValue();
            const float fb   = fbSm.getNextValue();
            gust.next (sr);

            float mono = buffer.getSample (0, idx);
            if (numCh > 1) mono = 0.5f * (mono + buffer.getSample (1, idx));
            envFollower.process (mono);
            const float nf = noiseFollower.process (mono);
            const float followGain = juce::jmap (follow, 1.0f, juce::jmin (1.0f, nf * 8.0f));

            for (int ch = 0; ch < numCh; ++ch)
            {
                auto& c = channels[(size_t) ch];
                float x = buffer.getSample (ch, idx);

                // ---- colored wind noise ----
                float wind = 0.0f;
                if (nLev > 1.0e-6f)
                {
                    const float raw = c.noise.next (color);
                    const float band = c.windFilter.bandpass (raw, fw[ch], q) * bandComp;
                    wind = (raw + (band - raw) * bandBlend) * ampGust * nLev * followGain;
                    windAbs += std::abs (wind);
                }

                if (noisePre) x += wind;

                // ---- phaser core ----
                float in = x + fb * c.lastWet;
                if (mode == feedbackMode)
                    in = std::tanh (in);
                float wet = c.chain.process (in, stages);
                if (! std::isfinite (wet)) { c.chain.reset(); wet = 0.0f; }   // never let a NaN escape
                c.lastWet = wet;

                if (mode == feedbackMode)
                    wet *= 1.0f - 0.45f * std::abs (fb);

                float out = x * (1.0f - mix) + wet * mix;
                if (! noisePre) out += wind;
                out *= outG;

                peak = juce::jmax (peak, std::abs (out));
                buffer.setSample (ch, idx, out);
            }
        }
    }

    // ---- publish telemetry for the UI ---------------------------------------
    const float mixNow = mixSm.getCurrentValue();
    const float amount = juce::jlimit (0.0f, 1.0f, effDepth * juce::jmin (1.0f, mixNow * 2.0f));
    float motion;
    if (mode == envelopeMode)
        motion = amount * juce::jmin (1.0f, envFollower.env * envScale);
    else
        motion = amount * (0.25f + 0.75f * juce::jmin (1.0f, (float) cycleHz * (mode == stepMode ? steps : 1) / 4.0f));

    telemetry.sweep.store (sweepPublished, std::memory_order_relaxed);
    telemetry.cornerHz.store (cornerPublished, std::memory_order_relaxed);
    telemetry.amount.store (amount, std::memory_order_relaxed);
    telemetry.motion.store (motion, std::memory_order_relaxed);
    telemetry.envelope.store (juce::jmin (1.0f, envFollower.env * envScale), std::memory_order_relaxed);
    telemetry.windLevel.store (juce::jmin (1.0f, windAbs / (float) (numSamples * numCh) * 8.0f), std::memory_order_relaxed);
    telemetry.gust.store (gust.value, std::memory_order_relaxed);
    telemetry.outPeak.store (peak, std::memory_order_relaxed);
    telemetry.effRateHz.store ((float) cycleHz, std::memory_order_relaxed);
    telemetry.effFeedback.store (effFb, std::memory_order_relaxed);
    telemetry.bpm.store ((float) bpm, std::memory_order_relaxed);
    telemetry.stages.store (stages, std::memory_order_relaxed);
    telemetry.hostSynced.store (hostLocked, std::memory_order_relaxed);
}

void NorthWindPhaserProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", currentPresetName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void NorthWindPhaserProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            const auto name = tree.getProperty ("presetName", "").toString();
            tree.removeProperty ("presetName", nullptr);
            apvts.replaceState (tree);

            // Restore the selection without reloading values, so edits made after
            // picking the preset survive (and the host's preset field matches).
            const int index = indexForName (name);
            currentProgram = index;
            if (index >= 0)
            {
                currentPresetName = getProgramName (index);
                loadedValues = valuesForPreset (index);
            }
            else
            {
                currentPresetName = name.isNotEmpty() ? name : juce::String ("Custom");
                loadedValues = currentValues();
            }
            ++presetListVersion;
        }
}

//==============================================================================
// Presets
//==============================================================================
static juce::File& presetFolderOverride()
{
    static juce::File f;
    return f;
}

void NorthWindPhaserProcessor::setUserPresetFolderOverride (const juce::File& folder) { presetFolderOverride() = folder; }

juce::File NorthWindPhaserProcessor::getUserPresetFolder()
{
    if (presetFolderOverride() != juce::File())
        return presetFolderOverride();
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("North Wind Audio").getChildFile ("North Wind Phaser").getChildFile ("Presets");
}

void NorthWindPhaserProcessor::rescanUserPresets()
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + presetExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });

    // Keep the selection on the same preset even if its position in the list moved.
    const bool wasUser = isUserPreset (currentProgram);
    userPresets = files;
    if (wasUser || currentProgram < 0 || currentProgram >= getNumPresets())
        currentProgram = indexForName (currentPresetName);
    ++presetListVersion;
}

int NorthWindPhaserProcessor::getNumPresets() const { return numFactoryPresets + userPresets.size(); }

int NorthWindPhaserProcessor::getNumPrograms()
{
    return numFactoryPresets + userSlots;
}

int NorthWindPhaserProcessor::getCurrentProgram()
{
    return juce::jlimit (0, getNumPrograms() - 1, currentProgram);
}

const juce::String NorthWindPhaserProcessor::getProgramName (int index)
{
    if (isFactoryPreset (index))
        return factoryPresets()[index].name;
    if (isUserPreset (index))
        return userPresets[index - numFactoryPresets].getFileNameWithoutExtension();
    return "(empty)";
}

int NorthWindPhaserProcessor::indexForName (const juce::String& name) const
{
    if (name.isEmpty())
        return -1;
    for (int i = 0; i < userPresets.size(); ++i)          // user presets win over factory names
        if (userPresets[i].getFileNameWithoutExtension() == name)
            return numFactoryPresets + i;
    for (int i = 0; i < numFactoryPresets; ++i)
        if (name == factoryPresets()[i].name)
            return i;
    return -1;
}

void NorthWindPhaserProcessor::setCurrentProgram (int index)
{
    // Called by the host (Cubase's preset field / program change). Empty slots do nothing.
    if (index < 0 || index >= getNumPresets() || index == currentProgram)
        return;
    loadPresetValues (index);
}

void NorthWindPhaserProcessor::selectPreset (int index)
{
    if (index < 0 || index >= getNumPresets())
        return;
    loadPresetValues (index);
    notifyHostProgramChanged();
}

void NorthWindPhaserProcessor::notifyHostProgramChanged()
{
    updateHostDisplay (ChangeDetails().withProgramChanged (true).withNonParameterStateChanged (true));
}

void NorthWindPhaserProcessor::loadPresetValues (int index)
{
    auto values = valuesForPreset (index);
    if (values.empty())
        return;
    currentProgram = index;
    currentPresetName = getProgramName (index);
    loadedValues = values;
    applyValues (values);
    ++presetListVersion;
}

void NorthWindPhaserProcessor::applyValues (const std::vector<float>& normalized)
{
    auto& params = getParameters();
    for (int i = 0; i < params.size() && i < (int) normalized.size(); ++i)
    {
        auto* p = params[i];
        if (std::abs (p->getValue() - normalized[(size_t) i]) < 1.0e-6f)
            continue;
        p->beginChangeGesture();
        p->setValueNotifyingHost (normalized[(size_t) i]);
        p->endChangeGesture();
    }
}

std::vector<float> NorthWindPhaserProcessor::currentValues() const
{
    std::vector<float> v;
    for (auto* p : getParameters())
        v.push_back (p->getValue());
    return v;
}

std::vector<float> NorthWindPhaserProcessor::valuesForPreset (int index) const
{
    std::vector<float> v;
    auto& params = getParameters();

    auto setPlain = [&] (const juce::String& id, float plain)
    {
        for (int i = 0; i < params.size(); ++i)
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (params[i]))
                if (rp->getParameterID() == id)
                    v[(size_t) i] = rp->convertTo0to1 (rp->getNormalisableRange().snapToLegalValue (plain));
    };

    if (isFactoryPreset (index))
    {
        for (auto* p : params) v.push_back (p->getDefaultValue());
        for (auto& pv : factoryPresets()[index].values)
        {
            if (pv.id == nullptr) break;
            setPlain (pv.id, pv.value);
        }
        return v;
    }

    if (isUserPreset (index))
    {
        auto xml = juce::XmlDocument::parse (userPresets[index - numFactoryPresets]);
        if (xml == nullptr || ! xml->hasTagName ("NorthWindPreset"))
            return {};
        for (auto* p : params) v.push_back (p->getDefaultValue());   // missing values fall back to INIT
        for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
            setPlain (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("value"));
        return v;
    }
    return {};
}

bool NorthWindPhaserProcessor::isPresetModified() const
{
    auto& params = getParameters();
    if (loadedValues.size() != (size_t) params.size())
        return false;
    for (int i = 0; i < params.size(); ++i)
        if (std::abs (params[i]->getValue() - loadedValues[(size_t) i]) > 1.0e-4f)
            return true;
    return false;
}

bool NorthWindPhaserProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim()).trim();
    if (name.isEmpty())
        return false;

    auto folder = getUserPresetFolder();
    if (! folder.createDirectory())
        return false;

    juce::XmlElement xml ("NorthWindPreset");
    xml.setAttribute ("name", name);
    xml.setAttribute ("format", 1);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", rp->getParameterID());
            e->setAttribute ("value", rp->convertFrom0to1 (rp->getValue()));
        }

    auto file = folder.getChildFile (name + presetExtension);
    if (! xml.writeTo (file))
        return false;

    currentPresetName = name;
    currentProgram = -1;
    rescanUserPresets();                       // finds the new file and selects it
    loadedValues = currentValues();
    notifyHostProgramChanged();
    return true;
}

bool NorthWindPhaserProcessor::deleteUserPreset (int index)
{
    if (! isUserPreset (index))
        return false;
    if (! userPresets[index - numFactoryPresets].deleteFile())
        return false;

    if (index == currentProgram)
    {
        // Keep the sound, but it no longer belongs to a preset.
        currentProgram = -1;
        currentPresetName = "Custom";
        loadedValues = currentValues();
    }
    rescanUserPresets();
    notifyHostProgramChanged();
    return true;
}

juce::AudioProcessorEditor* NorthWindPhaserProcessor::createEditor()
{
    return new NorthWindPhaserEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NorthWindPhaserProcessor();
}
