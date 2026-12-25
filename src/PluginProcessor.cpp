/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "PluginProcessor.h"
#include "SwtdLink.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "Kits.h"
#include "SwtdFolder.h"

using namespace hk;

namespace
{
juce::String textOf(int p, float v)
{
    char b[32];
    paramText(p, v, b, (int)sizeof b);
    return b;
}

/* a pattern into a stream and back (the project's state; version 2 adds the steps' parameter locks after it) */
void writePat(juce::OutputStream &o, const Pattern &p)
{
    o.writeByte((char)p.master);
    o.writeString(p.name);
    juce::uint64 g = 0;
    for (int s = 0; s < MAXSTEP; ++s)
        if (p.gacc[s])
            g |= (juce::uint64)1 << s;
    o.writeInt64((juce::int64)g);
    for (int t = 0; t < NINST; ++t) {
        o.writeByte((char)p.t[t].len);
        o.writeByte((char)p.t[t].scale);
        o.writeByte((char)p.t[t].dir);
        o.writeByte((char)p.t[t].shuffle);
        for (int s = 0; s < MAXSTEP; ++s) {
            const Step &st = p.s[t][s];
            o.writeByte((char)st.f);
            o.writeByte((char)st.rep);
            o.writeByte((char)st.odds);
            o.writeByte((char)st.shift);
        }
    }
    /* (version 2) the locks: how many steps have any, then each: track, step, which (a bit each), their values */
    int n = 0;
    for (int t = 0; t < NINST; ++t)
        for (int s = 0; s < MAXSTEP; ++s)
            n += p.s[t][s].locked() ? 1 : 0;
    o.writeShort((short)n);
    for (int t = 0; t < NINST; ++t)
        for (int s = 0; s < MAXSTEP; ++s) {
            const Step &st = p.s[t][s];
            if (!st.locked())
                continue;
            o.writeByte((char)t);
            o.writeByte((char)s);
            int mask = 0;
            for (int k = 0; k < NLOCK; ++k)
                mask |= st.lk[k] ? 1 << k : 0;
            o.writeShort((short)mask);
            for (int k = 0; k < NLOCK; ++k)
                if (st.lk[k])
                    o.writeByte((char)st.lk[k]);
        }
}

void readPat(juce::InputStream &in, Pattern &p, int version)
{
    p.clear();
    p.master = (uint8_t)juce::jlimit(1, MAXSTEP, (int)(uint8_t)in.readByte());
    in.readString().copyToUTF8(p.name, sizeof(p.name));
    auto g = (juce::uint64)in.readInt64();
    for (int s = 0; s < MAXSTEP; ++s)
        p.gacc[s] = ((g >> s) & 1u) != 0;
    for (int t = 0; t < NINST; ++t) {
        p.t[t].len = (uint8_t)juce::jlimit(1, MAXSTEP, (int)(uint8_t)in.readByte());
        p.t[t].scale = (uint8_t)juce::jlimit(0, NSCALE - 1, (int)(uint8_t)in.readByte());
        p.t[t].dir = (uint8_t)juce::jlimit(0, NDIR - 1, (int)(uint8_t)in.readByte());
        p.t[t].shuffle = (uint8_t)juce::jlimit(0, 7, (int)(uint8_t)in.readByte());
        for (int s = 0; s < MAXSTEP; ++s) {
            Step &st = p.s[t][s];
            st.f = (uint8_t)(in.readByte() & 3);
            st.rep = (uint8_t)juce::jlimit(1, 8, (int)(uint8_t)in.readByte());
            st.odds = (uint8_t)juce::jlimit(0, NODDS - 1, (int)(uint8_t)in.readByte());
            st.shift = (int8_t)juce::jlimit(-50, 50, (int)(int8_t)in.readByte());
        }
    }
    if (version >= 2) {
        int n = juce::jlimit(0, NINST * MAXSTEP, (int)in.readShort());
        for (int i = 0; i < n && !in.isExhausted(); ++i) {
            int t = (uint8_t)in.readByte(), s = (uint8_t)in.readByte();
            int mask = (uint16_t)in.readShort();
            for (int k = 0; k < 16; ++k)
                if ((mask >> k) & 1) {
                    auto v = (uint8_t)in.readByte();
                    if (t < NINST && s < MAXSTEP && k < NLOCK && LOCK_PARAM[t][k] >= 0)
                        p.s[t][s].lk[k] = v;
                }
        }
    }
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout HexenkesselProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < NPARAM; ++p) {
        const ParamDef &d = PARAMS[p];
        juce::ParameterID id{d.id, 1};
        switch (d.kind) {
        case K_ONOFF:
            layout.add(std::make_unique<juce::AudioParameterBool>(id, d.name, d.def >= 0.5f));
            break;
        case K_CHOICE: {
            juce::StringArray c;
            for (int i = 0; i < d.steps; ++i)
                c.add(d.choices[i]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, c, stepOf(p, d.def)));
            break;
        }
        case K_SET: {
            juce::StringArray c;
            for (int i = 0; i < d.steps; ++i)
                c.add("Set " + juce::String(i + 1));
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, c, stepOf(p, d.def)));
            break;
        }
        case K_PATTERN:
            layout.add(std::make_unique<juce::AudioParameterInt>(id, d.name, 0, NPATTERN - 1, 0,
                juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) {
                    return juce::String(v / 16 + 1) + "-" + juce::String(v % 16 + 1).paddedLeft('0', 2);
                })));
            break;
        case K_PCT:
        case K_BIPOLAR:
        case K_SWING:
        case K_BPM:
        case K_DB:
            layout.add(std::make_unique<juce::AudioParameterFloat>(id, d.name, juce::NormalisableRange<float>(0.0f, 1.0f),
                d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction([p](float v, int) { return textOf(p, v); })));
            break;
        }
    }
    return layout;
}

HexenkesselProcessor::HexenkesselProcessor()
    : AudioProcessor(buses()),
      apvts(*this, nullptr, "HEXENKESSEL", createLayout()), engine(std::make_unique<Engine>())
{
    for (int p = 0; p < NPARAM; ++p)
        params[p] = apvts.getParameter(PARAMS[p].id);
    for (auto &s : stepNow)
        s.store(-1);
    for (auto &m : meter)
        m.store(0.0f);
    engine->prepare(48000.0f);
    loadFactoryPatterns(engine->patterns);
    factory.assign(engine->patterns, engine->patterns + 16);
    for (int i = 0; i < NPATTERN; ++i)
        saved[(size_t)i] = engine->patterns[i];
    loadUserKits();
    kitLoaded = kitOf(0);
    setupRemote();
}

/* the phone remote: what a phone on the Wi-Fi gets (the kits are the host's programs: the phone's < >) */
void HexenkesselProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    remote.addValue("play", "Start / Stop", "PERFORM", K::toggle, [this] { return internalPlay.load() || hostPlaying.load() ? 1.0f : 0.0f; },
                    [this](float v) { setInternalPlay(v >= 0.5f); });
    remote.addParam("pattern", "Pattern", "PERFORM", K::choice);
    static const char *const ROLL[3] = {"Roll 1/8", "Roll 1/16", "Roll 1/32"};
    for (int z = 0; z < 3; ++z)
        remote.addValue("roll" + juce::String(z), ROLL[z], "PERFORM", K::hold,
                        [this, z] { return rollOn.load() && rollRate.load() == z ? 1.0f : 0.0f; },
                        [this, z](float v) {
                            if (v >= 0.5f) {
                                rollRate = z;
                                rollOn = true;
                            } else if (rollRate.load() == z)
                                rollOn = false;
                        });
    remote.addParam("swing", "Swing", "PERFORM");
    remote.addParam("accent", "Accent", "PERFORM");
    for (int i = 0; i < NINST; ++i)
        remote.addValue("mute" + juce::String(i), INST_SHORT[i], "MUTES", K::toggle, [this, i] { return (muteMask.load() >> i & 1u) ? 1.0f : 0.0f; },
                        [this, i](float v) {
                            const uint32_t m = muteMask.load();
                            muteMask = v >= 0.5f ? (m | 1u << i) : (m & ~(1u << i));
                        },
                        [this, i] { return juce::String((muteMask.load() >> i & 1u) ? "MUTED" : INST_SHORT[i]); });
    for (auto [id, label] : {std::pair{"bd1_level", "BD 1"}, {"bd2_level", "BD 2"}, {"ma_level", "Machine"}, {"sd_level", "Snare"},
                             {"cp_level", "Clap"}, {"rs_level", "Rimshot"}, {"ch_level", "Cl Hat"}, {"oh_level", "Op Hat"},
                             {"cr_level", "Crash"}, {"rd_level", "Ride"}})
        remote.addParam(id, label, "LEVELS");
    for (auto [id, label] : {std::pair{"co_gain", "Comp Gain"}, {"co_blend", "Comp Blend"}, {"co_thresh", "Threshold"}, {"co_ratio", "Ratio"},
                             {"drive", "Drive"}, {"drive_blend", "Drive Blend"}, {"volume", "Volume"}})
        remote.addParam(id, label, "MASTER");
    remote.setStatusGetter([this] {
        return params[P_PATTERN]->getCurrentValueAsText() + " - " + params[P_TEMPO]->getCurrentValueAsText() +
               (internalPlay.load() || hostPlaying.load() ? " - PLAYING" : "");
    });
    remote.start();
}

/* ------------------------------------------------------------------------------------------ the kits */
int HexenkesselProcessor::getNumPrograms() { return NKITS + (int)userKits.size(); }

std::vector<float> HexenkesselProcessor::kitOf(int index) const
{
    std::vector<float> v((size_t)NKITPARAM);
    if (index >= NKITS && index - NKITS < (int)userKits.size())
        v = userKits[(size_t)(index - NKITS)].v;
    else
        kitValues(index, v.data());
    v.resize((size_t)NKITPARAM, 0.0f);
    return v;
}

void HexenkesselProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;
    if (juce::MessageManager::existsAndIsCurrentThread())
        beforeKit();
    currentKit = index;
    kitLoaded = kitOf(index);
    for (int p = 0; p < NKITPARAM; ++p)
        params[p]->setValueNotifyingHost(kitLoaded[(size_t)p]);
}

const juce::String HexenkesselProcessor::getProgramName(int index)
{
    if (index >= 0 && index < NKITS)
        return KITS[index].name;
    if (index >= NKITS && index - NKITS < (int)userKits.size())
        return userKits[(size_t)(index - NKITS)].name;
    return {};
}

bool HexenkesselProcessor::kitEdited()
{
    if ((int)kitLoaded.size() != NKITPARAM)
        return false;
    for (int p = 0; p < NKITPARAM; ++p)
        if (std::fabs(params[p]->getValue() - kitLoaded[(size_t)p]) > 0.002f)
            return true;
    return false;
}

juce::File HexenkesselProcessor::kitFolder()
{
    return swtd::folder::of("HEXENKESSEL").getChildFile("Kits");
}

void HexenkesselProcessor::loadUserKits()
{
    userKits.clear();
    auto files = kitFolder().findChildFiles(juce::File::findFiles, false, "*.hexkit");
    files.sort();
    for (auto &f : files) {
        std::unique_ptr<juce::XmlElement> x(juce::XmlDocument::parse(f));
        if (!x || !x->hasTagName("HEXENKESSEL_KIT"))
            continue;
        UserKit k;
        k.name = x->getStringAttribute("name", f.getFileNameWithoutExtension());
        k.v.resize((size_t)NKITPARAM);
        for (int p = 0; p < NKITPARAM; ++p)
            k.v[(size_t)p] = (float)juce::jlimit(0.0, 1.0, x->getDoubleAttribute(PARAMS[p].id, PARAMS[p].def));
        userKits.push_back(std::move(k));
    }
}

int HexenkesselProcessor::saveKit(const juce::String &name)
{
    auto n = name.trim().isEmpty() ? juce::String("MY KIT") : name.trim().substring(0, 24);
    juce::XmlElement x("HEXENKESSEL_KIT");
    x.setAttribute("name", n);
    for (int p = 0; p < NKITPARAM; ++p)
        x.setAttribute(PARAMS[p].id, (double)params[p]->getValue());
    auto dir = kitFolder();
    if (!dir.createDirectory())
        return -1;
    auto f = dir.getChildFile(juce::File::createLegalFileName(n) + ".hexkit");
    if (!x.writeTo(f))
        return -1;
    loadUserKits();
    for (int i = 0; i < (int)userKits.size(); ++i)
        if (userKits[(size_t)i].name == n) {
            currentKit = NKITS + i;
            kitLoaded = userKits[(size_t)i].v;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return NKITS + i;
        }
    return -1;
}

void HexenkesselProcessor::songAppend(int pattern)
{
    beforeSong();
    const juce::SpinLock::ScopedLockType l(patLock);
    if ((int)song.size() < 16)
        song.push_back({juce::jlimit(0, NPATTERN - 1, pattern), 1});
}

void HexenkesselProcessor::songClear()
{
    beforeSong();
    const juce::SpinLock::ScopedLockType l(patLock);
    song.clear();
}

void HexenkesselProcessor::songSetRepeats(int part, int repeats)
{
    beforeSong();
    const juce::SpinLock::ScopedLockType l(patLock);
    if (part >= 0 && part < (int)song.size())
        song[(size_t)part].repeats = juce::jlimit(1, 9, repeats);
}

std::vector<HexenkesselProcessor::Part> HexenkesselProcessor::songCopy() const
{
    const juce::SpinLock::ScopedLockType l(patLock);
    return song;
}

void HexenkesselProcessor::writePattern(int i)
{
    const juce::SpinLock::ScopedLockType l(patLock);
    i = juce::jlimit(0, NPATTERN - 1, i);
    saved[(size_t)i] = engine->patterns[i];
}

void HexenkesselProcessor::reloadPattern(int i)
{
    beforePattern(juce::jlimit(0, NPATTERN - 1, i), "RELOAD");
    const juce::SpinLock::ScopedLockType l(patLock);
    i = juce::jlimit(0, NPATTERN - 1, i);
    engine->patterns[i] = saved[(size_t)i];
}

uint32_t HexenkesselProcessor::silenced() const
{
    uint32_t m = muteMask.load();
    if (soloMask.load())
        m |= ~soloMask.load() & ((1u << NINST) - 1u);
    return m;
}

/* the main output and, switched off until the host turns them on, a stereo output for each drum */
juce::AudioProcessor::BusesProperties HexenkesselProcessor::buses()
{
    auto b = BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true);
    for (int i = 0; i < NINST; ++i)
        b = b.withOutput(INST_NAME[i], juce::AudioChannelSet::stereo(), false);
    return b;
}

bool HexenkesselProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto o = layouts.getMainOutputChannelSet();
    if (o != juce::AudioChannelSet::stereo() && o != juce::AudioChannelSet::mono())
        return false;
    for (int b = 1; b < layouts.outputBuses.size(); ++b) {
        auto s = layouts.getChannelSet(false, b);
        if (!s.isDisabled() && s != juce::AudioChannelSet::stereo() && s != juce::AudioChannelSet::mono())
            return false;
    }
    return true;
}

void HexenkesselProcessor::prepareToPlay(double sampleRate, int)
{
    const juce::SpinLock::ScopedLockType l(patLock);
    engine->prepare((float)sampleRate);          /* (the patterns stay) */
    internalPpq = 0.0;
}

Pattern HexenkesselProcessor::patternCopy(int i) const
{
    const juce::SpinLock::ScopedLockType l(patLock);
    return engine->patterns[juce::jlimit(0, NPATTERN - 1, i)];
}

void HexenkesselProcessor::beforePattern(int i, const char *what)
{
    history.before("pattern " + juce::String(i), what, [this, i]() -> swtd::History::Restore {
        return [this, i, p = std::make_shared<Pattern>(patternCopy(i))] {
            const juce::SpinLock::ScopedLockType l(patLock);
            engine->patterns[i] = *p;
        };
    });
}

void HexenkesselProcessor::beforeRecording()
{
    history.close();
    history.before("recording", "RECORDING", [this]() -> swtd::History::Restore {
        auto all = std::make_shared<std::vector<Pattern>>();
        for (int i = 0; i < NPATTERN; ++i) all->push_back(patternCopy(i));
        return [this, all] {
            const juce::SpinLock::ScopedLockType l(patLock);
            for (int i = 0; i < NPATTERN; ++i) engine->patterns[i] = (*all)[(size_t)i];
        };
    });
    history.close();
}

void HexenkesselProcessor::beforeSong()
{
    history.before("song", "SONG", [this]() -> swtd::History::Restore {
        return [this, s = songCopy()] { const juce::SpinLock::ScopedLockType l(patLock); song = s; };
    });
}

void HexenkesselProcessor::beforeKit()
{
    history.before("kit", "KIT", [this]() -> swtd::History::Restore {
        std::vector<float> v;
        for (int p = 0; p < NKITPARAM; ++p) v.push_back(params[p]->getValue());
        return [this, v, k = currentKit.load(), base = kitLoaded] {
            currentKit = k;
            kitLoaded = base;
            for (int p = 0; p < NKITPARAM; ++p)
                if (params[p]->getValue() != v[(size_t)p]) {
                    swtd::gestureBegin(params[p]);
                    params[p]->setValueNotifyingHost(v[(size_t)p]);
                    swtd::gestureEnd(params[p]);
                }
        };
    });
}

void HexenkesselProcessor::setPattern(int i, const Pattern &p)
{
    i = juce::jlimit(0, NPATTERN - 1, i);
    { const Pattern now = patternCopy(i); if (std::memcmp(&now, &p, sizeof(Pattern)) == 0) return; }
    beforePattern(i, "STEPS");
    const juce::SpinLock::ScopedLockType l(patLock);
    engine->patterns[juce::jlimit(0, NPATTERN - 1, i)] = p;
}

void HexenkesselProcessor::hit(int inst, float vel, bool accent)
{
    int a, n, b, m;
    hitFifo.prepareToWrite(1, a, n, b, m);
    if (n > 0) {
        hits[(size_t)a] = {inst, vel, accent};
        hitFifo.finishedWrite(1);
    }
}

/* SWTD Link, for a host that leads: every pattern in use (the first 16) and the song */
static int linkVel(const hk::Pattern &p, int t, int at)
{
    const int k = leadStep(p, t, at);
    if (k < 0 || !(p.s[t][k].f & S_ON)) return 0;
    return (p.s[t][k].f & S_ACC) || p.gacc[at % std::max(1, (int)p.master)] ? 127 : 100;
}

static bool same(const hk::Pattern &a, const hk::Pattern &b)
{
    if (a.master != b.master || std::strncmp(a.name, b.name, sizeof(a.name)) != 0) return false;
    for (int s = 0; s < MAXSTEP; ++s) if (a.gacc[s] != b.gacc[s]) return false;
    for (int t = 0; t < NINST; ++t) {
        if (std::memcmp(&a.t[t], &b.t[t], sizeof(a.t[t])) != 0 || std::memcmp(a.s[t], b.s[t], sizeof(a.s[t])) != 0) return false;     /* (bytes only, no gaps) */
    }
    return true;
}

/* a factory pattern nobody has touched counts as free: all 16 are full, else no clip in the host could get one of its own */
bool HexenkesselProcessor::freeForHost(int i, const hk::Pattern &now, const std::vector<Part> &sg) const
{
    if (i == stepOf(P_PATTERN, params[P_PATTERN]->getValue()) || (hostUses.load() >> i & 1u)) return false;
    for (auto &p : sg) if (p.pattern == i) return false;
    return same(now, factory[(size_t)i]);
}

void HexenkesselProcessor::writeLink(juce::XmlElement &xml) const
{
    std::vector<swtd::link::Pattern> ps;
    std::vector<swtd::link::Part> parts;
    const auto sg = songCopy();
    const bool songOn = songMode.load() && !sg.empty();
    const int cur = stepOf(P_PATTERN, params[P_PATTERN]->getValue());
    auto fit = [this](int i) { return i < 16 ? leadLength(patternCopy(i)) : 0; };
    auto nameOf = [](int i) { return juce::String::charToString((juce::juce_wchar)('A' + i / 16)) + juce::String(i % 16 + 1); };
    bool fits = true;
    if (songOn)
        for (auto &pt : sg) {
            const int len = (pt.pattern < 16 ? (int)patternCopy(pt.pattern).master : 0) * juce::jmax(1, pt.repeats);
            fits = fits && fit(pt.pattern) > 0 && len % 16 == 0;
            swtd::link::Part q;
            q.name = nameOf(pt.pattern); q.pattern = pt.pattern; q.bars = juce::jmax(1, len / 16);
            parts.push_back(q);
        }
    else
        fits = fit(cur) > 0;
    if (!fits) { swtd::link::whole(xml, false); return; }      /* (a speed or a direction no grid can show: it plays itself) */
    auto add = [&](int i) {
        const hk::Pattern p = patternCopy(i);
        swtd::link::Pattern q;
        q.n = i; q.length = leadLength(p);
        q.name = juce::String(p.name).trim();
        if (q.name.isEmpty()) q.name = nameOf(i);
        for (int t = 0; t < NINST; ++t) {
            swtd::link::Row w;
            w.note = noteOf(t);
            for (int s = 0; s < q.length; ++s) {
                w.steps.push_back(linkVel(p, t, s));
                w.chance.push_back(100);
            }
            q.rows.push_back(w);
        }
        if (!p.empty() || i == cur) ps.push_back(q);
    };
    if (cur < 16 && fit(cur) > 0) add(cur);
    std::vector<int> taken;
    for (int i = 0; i < 16; ++i) {
        if (i != cur && freeForHost(i, patternCopy(i), sg)) continue;
        if (fit(i) == 0) taken.push_back(i);                   /* (no grid can show it: a host must not write over it) */
        else if (i != cur) add(i);
    }
    swtd::link::whole(xml, true, ps, parts);
    swtd::link::taken(xml, taken);
}

/* SWTD Link: a voice of one of the patterns as the host has it now, or a pattern copied with everything in it (audio thread,
   under the lock). Where the host's grid shows a step several times (a short track, a direction), the place that changed
   counts, and the others follow it */
bool HexenkesselProcessor::hostMessage(const juce::MidiMessage &m)
{
    int pn = 0, note = 0, len = 0;
    juce::uint8 vel[64], prob[64];
    const int kind = swtd::link::readHost(m, pn, note, len, vel, prob, 64);
    if (kind == 0) return false;
    if (kind == 3) { engine->patterns[note] = engine->patterns[pn]; hostUses.fetch_or(1u << pn | 1u << note); return true; }
    hk::Pattern &p = engine->patterns[pn];
    if (freeForHost(pn, p, song)) p.clear();                   /* (the host took it for an empty one) */
    hostUses.fetch_or(1u << pn);
    const hk::Pattern was = p;
    auto cls = [](int v) { return v == 0 ? 0 : v >= 114 ? 2 : 1; };
    for (int t = 0; t < NINST; ++t)
        if (noteOf(t) == note)
            for (int i = 0; i < len; ++i) {
                const int k = leadStep(was, t, i), c = cls(vel[i]);
                if (k < 0 || c == cls(linkVel(was, t, i))) continue;
                auto &f = p.s[t][k].f;
                f = (uint8_t)(c == 0 ? f & ~S_ON : (f & ~S_ACC) | S_ON | (c == 2 ? S_ACC : 0));
            }
    return true;
}

void HexenkesselProcessor::handleMidi(const juce::MidiMessage &m)
{
    if (m.isSysEx()) { hostMessage(m); return; }
    if (engine->led && m.isNoteOn())
        for (int i = 0; i < NINST; ++i)
            if (m.getNoteNumber() == noteOf(i) && engine->hostHit(i, m.getChannel() - 1, blockPpq)) {
                hostUses.fetch_or(1u << (m.getChannel() - 1));
                return;
            }
    if (m.isNoteOff()) {
        for (int i = 0; i < NINST; ++i)
            if (m.getNoteNumber() == noteOf(i))
                heldNotes &= ~(1u << i);
        return;
    }
    if (!m.isNoteOn())
        return;
    for (int i = 0; i < NINST; ++i)
        if (m.getNoteNumber() == noteOf(i)) {
            Hit h;
            int v = m.getVelocity();
            h.vel = (float)v / 127.0f;
            h.accent = v >= 100;
            engine->play(i, h);
            heldNotes |= 1u << i;
            midiSeen = juce::Time::getMillisecondCounter() + 120;
            if (recording.load())
                engine->record(i, h, blockPpq, !unquantized.load());
        }
}

bool HexenkesselProcessor::dragTake(swtd::drag::Take &t)
{
    /* the tempo: the host's (as last seen) - or the knob's in the standalone app */
    double bpm = lastBpm.load();
    if (bpm < 20.0 || bpm > 400.0)
        bpm = bpmOf(params[P_TEMPO]->getValue());
    const int pat = stepOf(P_PATTERN, params[P_PATTERN]->getValue());
    const Pattern pc = patternCopy(pat);
    auto e = std::make_unique<Engine>();
    t.sampleRate = getSampleRate() > 8000.0 ? getSampleRate() : 48000.0;
    e->prepare((float)t.sampleRate);
    for (int p = 0; p < NPARAM; ++p)
        e->setParam(p, params[p]->getValue());
    e->patterns[pat] = pc;
    e->live.mute = silenced();
    t.bpm = bpm;
    /* one pass: the master length (in sixteenths) - after it every track starts again */
    t.beats = std::max(1, (int)pc.master) * 0.25;
    t.name = juce::String(pc.name).trim();
    if (t.name.isEmpty())
        t.name = "Pattern " + juce::String(pat + 1);
    t.channel = 10;
    std::vector<Engine::Logged> hits;
    e->log = &hits;
    Transport tr;
    tr.playing = true;
    tr.bpm = bpm;
    const double spb = bpm / 60.0 / t.sampleRate;
    swtd::drag::renderLoop(t, [&](float *L, float *R, int n) {
        e->process(L, R, n, tr);
        tr.ppq += n * spb;
    });
    /* the notes of the pass kept (the second) */
    const long long len = t.audio.getNumSamples();
    for (const auto &h : hits) {
        if (h.at < len || h.at >= 2 * len || h.inst < 0 || h.inst >= NINST)
            continue;
        swtd::drag::Note n;
        n.beat = (double)(h.at - len) * spb;
        n.note = noteOf(h.inst);
        n.vel = h.h.accent ? 127 : juce::jlimit(1, 126, (int)std::lround(h.h.vel * 100.0f));
        n.len = 0.0625;
        t.notes.push_back(n);
    }
    return true;
}

void HexenkesselProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    Engine &e = *engine;
    for (int p = 0; p < NPARAM; ++p)
        e.setParam(p, params[p]->getValue());

    /* the clock: the host's while it plays; else the panel's own (the host's tempo if it has one) */
    Transport t;
    double bpm = bpmOf(params[P_TEMPO]->getValue());
    bool hostPlay = false;
    double hostPpq = 0.0;
    bool hostTells = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            hostPlay = pos->getIsPlaying();
            if (auto b = pos->getBpm())   /* playing with the host: always its tempo; else ours, once it was tapped or turned */
                if (wrapperType != wrapperType_Standalone && ((hostPlay && followHost.load()) || !ownTempo.load()))
                    bpm = *b;
            if (auto q = pos->getPpqPosition())
                hostPpq = *q, hostTells = true;
        }
    const bool dawPlays = hostPlay && wrapperType != wrapperType_Standalone;
    if (wrapperType == wrapperType_Standalone || !followHost.load())
        hostPlay = false;
    e.led = beat.load() && dawPlays;             /* (linked and the DAW stands: PLAY plays the own pattern, to try things) */
    if (beat.load())
        hostPlay = e.led;
    if (dawMode.load()) {                        /* (DAW: the sequencer quiet, the notes play the drums) */
        hostPlay = false;
        internalPlay.store(false);
    }
    const double len = juce::jmax(0.0, bpm) / 60.0 / getSampleRate() * n;   /* this block, in beats */
    if (hostPlay) {
        t.playing = true;
        clock.block(hostTells, hostPpq, len, n / (0.05 * getSampleRate()));
        if (clock.jumped)
            e.rebase(clock.lap);
        t.ppq = clock.from;
        t.end = clock.to;
        internalPlay.store(false);
    } else if (internalPlay.load()) {
        if (!engineWasInternal)
            internalPpq = 0.0;
        t.playing = true;
        t.ppq = internalPpq;
        t.end = internalPpq + len;
    }
    if (!hostPlay)
        clock.stop();
    engineWasInternal = !hostPlay && internalPlay.load();
    t.bpm = bpm;
    lastBpm.store(bpm);
    hostPlaying.store(hostPlay);

    /* the panel's live controls */
    {
        Live &lv = e.live;
        lv.mute = silenced();
        static const float ROLL_BEATS[3] = {0.5f, 0.25f, 0.125f};
        lv.roll = rollOn.load() ? (rollMask.load() | heldNotes) : 0u;
        lv.rollBeats = ROLL_BEATS[juce::jlimit(0, 2, rollRate.load())];
        lv.rec = recording.load();
        const juce::SpinLock::ScopedTryLockType l(patLock);
        if (l.isLocked()) {
            lv.songOn = songMode.load() && !song.empty();
            lv.songLen = (int)song.size();
            lv.songStop = songStop.load();
            for (size_t i = 0; i < song.size() && i < 16; ++i) {
                lv.songPat[i] = song[i].pattern;
                lv.songRep[i] = song[i].repeats;
            }
        }
    }
    /* every channel past the main pair silent first - the drums' own outputs are written below (clearing them
       afterwards, as until 0.6.4, left SPLIT without a sound) */
    for (int c = 2; c < buffer.getNumChannels(); ++c)
        buffer.clear(c, 0, n);
    auto mainOut = getBusBuffer(buffer, false, 0);
    float *L = mainOut.getWritePointer(0);
    float *R = mainOut.getNumChannels() > 1 ? mainOut.getWritePointer(1) : nullptr;
    /* OUTS: MIX - every drum in the main mix and the own outputs silent (a host that sums them, like Logic's collapsed
       multi-output channel, would play them twice); SPLIT - a drum with its own output switched on goes there only */
    for (int i = 0; i < NINST; ++i) {
        e.sep[i] = nullptr;
        if (i + 1 < getBusCount(false) && getBus(false, i + 1)->isEnabled()) {
            auto o = getBusBuffer(buffer, false, i + 1);
            if (o.getNumChannels() > 0) {
                o.clear();
                if (splitOuts.load())
                    e.sep[i] = o.getWritePointer(0);
            }
        }
    }
    e.sepOnly = splitOuts.load();
    e.sepAt = 0;
    double spb = n > 0 && t.playing ? (t.end - t.ppq) / n : 0.0;
    auto beatAt = [&](int i) { return i >= n ? t.end : t.ppq + i * spb; };      /* (every seam has one value) */
    const juce::SpinLock::ScopedTryLockType lock(patLock);
    if (!lock.isLocked()) {
        /* the panel is writing a pattern this instant: its steps come with the next block (none is
           lost, and a song stays where it is) */
        waiting.keep(midi, n, t.ppq);
        Transport idle = t;
        idle.end = t.ppq;
        if (std::isnan(late) && t.playing)
            late = t.ppq;
        e.sepAt = 0;
        e.process(L, R, n, idle);
    } else {
        if (t.playing && !clock.jumped && t.ppq >= late && t.ppq - late < 0.5 && n > 0)   /* (what the last block left) */
            t.ppq = late, spb = (t.end - t.ppq) / n;
        late = std::nan("");
        blockPpq = t.ppq;
        {
            int a, cnt, b, m2;
            hitFifo.prepareToRead(hitFifo.getNumReady(), a, cnt, b, m2);
            auto playKey = [&](const KeyHit &k) {
                Hit h;
                h.vel = k.vel;
                h.accent = k.accent;
                e.play(k.inst, h);
                if (recording.load() && !e.live.roll)
                    e.record(k.inst, h, t.ppq, !unquantized.load());
            };
            for (int i = 0; i < cnt; ++i)
                playKey(hits[(size_t)(a + i)]);
            for (int i = 0; i < m2; ++i)
                playKey(hits[(size_t)(b + i)]);
            hitFifo.finishedRead(cnt + m2);
        }
        waiting.give(t.bpm / 60.0 / getSampleRate(), [this](const juce::MidiMessage &m, double beats) { blockPpq = beats; handleMidi(m); });
        int at = 0;
        for (const auto meta : midi) {
            int pos = juce::jlimit(0, n, meta.samplePosition);
            if (pos > at) {
                Transport seg = t;
                seg.ppq = beatAt(at);
                seg.end = beatAt(pos);
                e.sepAt = at;
                e.process(L + at, R ? R + at : nullptr, pos - at, seg);
                at = pos;
            }
            blockPpq = beatAt(at);
            handleMidi(meta.getMessage());
        }
        if (at < n) {
            Transport seg = t;
            seg.ppq = beatAt(at);
            seg.end = beatAt(n);
            e.sepAt = at;
            e.process(L + at, R ? R + at : nullptr, n - at, seg);
        }
    }
    /* a drum's own output: its sound on both sides */
    for (int i = 0; i < NINST; ++i)
        if (e.sep[i] != nullptr) {
            auto o = getBusBuffer(buffer, false, i + 1);
            for (int c = 1; c < o.getNumChannels(); ++c)
                o.copyFrom(c, 0, o, 0, 0, n);
        }
    if (t.playing && !hostPlay)
        internalPpq = t.end;
    /* the song's end with STOP: the panel's own clock stops */
    if (e.songEnded.exchange(false) && !hostPlay)
        internalPlay.store(false);
    for (int i = 0; i < NINST; ++i) {
        stepNow[i].store(e.stepNow[i].load());
        meter[i].store(e.meter[i].load());
    }
    masterNow.store(e.masterNow.load());
    patternNow.store(e.activePattern());
    songPartNow.store(e.songPart());
    reduction.store(e.reduction.load());
}

void HexenkesselProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    /* the patterns: only those not empty, each with its number */
    juce::MemoryOutputStream pats;
    pats.writeInt(2);
    {
        const juce::SpinLock::ScopedLockType l(patLock);
        int cnt = 0;
        for (int i = 0; i < NPATTERN; ++i)
            cnt += engine->patterns[i].empty() && engine->patterns[i].name[0] == 0 ? 0 : 1;
        pats.writeInt(cnt);
        for (int i = 0; i < NPATTERN; ++i)
            if (!(engine->patterns[i].empty() && engine->patterns[i].name[0] == 0)) {
                pats.writeShort((short)i);
                writePat(pats, engine->patterns[i]);
            }
    }
    xml->setAttribute("patterns", pats.getMemoryBlock().toBase64Encoding());
    juce::StringArray sg;
    for (auto &p : songCopy())
        sg.add(juce::String(p.pattern) + "x" + juce::String(p.repeats));
    xml->setAttribute("song", sg.joinIntoString(","));
    xml->setAttribute("songStop", songStop.load());
    xml->setAttribute("ownTempo", ownTempo.load());
    xml->setAttribute("kit", currentKit.load());
    xml->setAttribute("hostUses", (int)hostUses.load());
    xml->setAttribute("outs", splitOuts.load() ? "SPLIT" : "MIX");
    xml->setAttribute("midimap", gmMap.load() ? "GM" : "OLD");
    xml->setAttribute("mode", beat.load() ? "BEAT" : dawMode.load() ? "DAW" : "DAWLESS");
    xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("seq", seqOpen.load() ? 1 : 0);
    xml->setAttribute("uiScaleSet", uiScaleSet.load());
    {                                            /* SWTD Link: D4WN reads the voices and their knobs from here */
        static const char *const words[] = {"bd1","bd2","ma mach","sd","cp","rs","ch hh","oh hh","cr cy","rd cy"};
        std::vector<swtd::link::Voice> vs;
        for (int i = 0; i < NINST; ++i) {
            swtd::link::Voice v;
            v.name = INST_NAME[i];
            v.note = noteOf(i);
            v.params = swtd::link::knobs(*this, juce::StringArray::fromTokens(words[i], " ", ""));
            vs.push_back(v);
        }
        swtd::link::write(*xml, vs, "mode", "BEAT");
        swtd::link::seqView(*xml, "seq", "1");
        writeLink(*xml);
    }
    copyXmlToBinary(*xml, destData);
}

void HexenkesselProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType()))
        return;
    juce::MemoryBlock mb;
    if (mb.fromBase64Encoding(xml->getStringAttribute("patterns"))) {
        juce::MemoryInputStream in(mb, false);
        const int version = in.readInt();
        if (version == 1 || version == 2) {
            std::vector<Pattern> ps((size_t)NPATTERN);
            int cnt = juce::jlimit(0, NPATTERN, in.readInt());
            bool ok = true;
            for (int k = 0; k < cnt && ok; ++k) {
                int i = (int)in.readShort();
                if (i < 0 || i >= NPATTERN || in.isExhausted())
                    ok = false;
                else
                    readPat(in, ps[(size_t)i], version);
            }
            if (ok) {
                const juce::SpinLock::ScopedLockType l(patLock);
                for (int i = 0; i < NPATTERN; ++i)
                    engine->patterns[i] = saved[(size_t)i] = ps[(size_t)i];
            }
        }
    }
    xml->removeAttribute("patterns");
    {
        juce::StringArray sg;
        sg.addTokens(xml->getStringAttribute("song"), ",", "");
        sg.removeEmptyStrings();
        const juce::SpinLock::ScopedLockType l(patLock);
        song.clear();
        for (auto &s : sg)
            if ((int)song.size() < 16)
                song.push_back({juce::jlimit(0, NPATTERN - 1, s.upToFirstOccurrenceOf("x", false, false).getIntValue()),
                                juce::jlimit(1, 9, s.fromFirstOccurrenceOf("x", false, false).getIntValue())});
    }
    songStop = xml->getBoolAttribute("songStop", false);
    ownTempo = xml->getBoolAttribute("ownTempo", false);
    xml->removeAttribute("ownTempo");
    xml->removeAttribute("song");
    xml->removeAttribute("songStop");
    if (xml->hasAttribute("uiScale")) {
        uiScale = (float)xml->getDoubleAttribute("uiScale", 0.75);
        seqOpen = xml->getBoolAttribute("seq", false);
        uiScaleSet = xml->getBoolAttribute("uiScaleSet", false);
    }
    xml->removeAttribute("uiScale");
    xml->removeAttribute("uiScaleSet");
    int kit = xml->getIntAttribute("kit", 0);
    xml->removeAttribute("kit");
    splitOuts = xml->getStringAttribute("outs", "MIX") == "SPLIT";
    gmMap = xml->getStringAttribute("midimap", "OLD") == "GM";   /* (a project from before keeps the old map) */
    dawMode = xml->getStringAttribute("mode", "DAWLESS") == "DAW";
    beat = xml->getStringAttribute("mode") == "BEAT";
    hostUses = xml->hasAttribute("hostUses") ? (juce::uint32)xml->getIntAttribute("hostUses") : beat.load() ? 0xffffu : 0u;   /* (a song from before: all are the host's) */
    if (juce::MessageManager::existsAndIsCurrentThread())
        history.clear();
    for (auto *a : {"hostUses", "outs", "midimap", "mode"})
        xml->removeAttribute(a);
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    /* every parameter set to the value the project saved - also where the tree did not change (a switch the host
     * had left between its positions would otherwise stay there) */
    for (int p = 0; p < NPARAM; ++p) {
        auto node = apvts.state.getChildWithProperty("id", juce::String(PARAMS[p].id));
        if (node.isValid() && node.hasProperty("value")) {
            float v = params[p]->convertTo0to1((float)(double)node.getProperty("value"));
            if (std::fabs(params[p]->getValue() - v) > 1e-6f)
                params[p]->setValueNotifyingHost(v);
        }
    }
    /* the kit the project had (its knobs as the project saved them: edited or not) */
    currentKit = juce::jlimit(0, juce::jmax(0, getNumPrograms() - 1), kit);
    kitLoaded = kitOf(currentKit.load());
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HexenkesselProcessor(); }
