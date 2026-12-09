// =============================================================================
//  Net Tune v2 presets - tuned for a Rode NT1 into FL Studio.
//  "Mode" presets are built to get close to each artist's vocal sound
//  (tuning style, EQ curve, saturation, texture, space). They are not the
//  artists' real settings and are not official or endorsed.
//  Presets never change Key / Scale - set those to your beat.
// =============================================================================
#pragma once

#include "NetDSP.h"
#include <vector>

struct NetPreset
{
    const char*  name;
    int          group;   // 0 = V2 Modes, 1 = V1 Classics
    nets::Params p;
};

namespace presetdetail
{
using nets::Params;

// EQ helper: set one pro-EQ band
inline void band (Params& p, int b, float freq, float gainDb, float q = 1.0f, bool on = true)
{
    p.eqBandOn[b] = on; p.eqFreq[b] = freq; p.eqGain[b] = gainDb; p.eqQ[b] = q;
}

inline Params tune (float retune, float hum, float amount = 1.0f, float pitch = 0.0f)
{
    Params p; p.retuneMs = retune; p.humanize = hum; p.tuneAmount = amount; p.pitchSemis = pitch;
    return p;
}

// v1 presets: identical sound to Nets Tune v1 (flat pro EQ, no FX)
inline Params v1 (float retune, float hum, float amt, float iso, float body, float air, float comp,
                  float enh, float grit, float soothe, float deess, float width, float out)
{
    Params p = tune (retune, hum, amt);
    p.isolate = iso; p.bodyDb = body; p.airDb = air; p.comp = comp; p.enhance = enh; p.grit = grit;
    p.soothe = soothe; p.deess = deess; p.width = width; p.outputDb = out;
    p.eqBandOn[0] = false;
    return p;
}

inline std::vector<NetPreset> build()
{
    std::vector<NetPreset> v;

    // ------------------------------------------------------------ V2 MODES
    v.push_back ({ "NT1 Clean Start",                 0, v1 (20, .30f, 1, .40f,  0.0f, 2.0f, .40f, .35f, .00f, .40f, .40f, 1.00f,  0.0f) });
    {   // bright, melodic pluggnb/rage: clean top, glossy air, light chorus shimmer
        Params p = tune (3, 0.10f);
        p.isolate = 0.45f; p.bodyDb = 0; p.airDb = 1.0f;
        band (p, 0, 110, 0); band (p, 1, 150, -1.5f, 0.7f); band (p, 2, 300, -2.0f, 1.0f);
        band (p, 3, 1500, 0.5f, 0.8f); band (p, 4, 4500, 2.5f, 0.8f); band (p, 5, 11000, 4.0f, 0.7f);
        p.comp = 0.62f; p.enhance = 0.60f; p.grit = 0.08f; p.soothe = 0.55f; p.deess = 0.55f;
        p.chorus = 0.25f; p.chorusRate = 0.7f; p.space = 0.14f; p.spaceSize = 0.45f; p.width = 1.30f;
        v.push_back ({ "KRBY Mode", 0, p });
    }
    {   // bouncy, upfront, chesty but clear
        Params p = tune (6, 0.15f);
        p.isolate = 0.45f; p.airDb = 1.0f;
        band (p, 0, 100, 0); band (p, 1, 140, 1.0f, 0.7f); band (p, 2, 350, -2.5f, 1.1f);
        band (p, 3, 2500, 1.5f, 0.9f); band (p, 4, 5000, 1.0f, 1.0f); band (p, 5, 10000, 3.0f, 0.7f);
        p.comp = 0.60f; p.enhance = 0.50f; p.grit = 0.05f; p.soothe = 0.45f; p.deess = 0.45f;
        p.chorus = 0.15f; p.chorusRate = 0.9f; p.space = 0.08f; p.spaceSize = 0.35f; p.width = 1.15f;
        v.push_back ({ "boolymon Mode", 0, p });
    }
    {   // layered, reverby, garbled, bent hard by the tuner, distorted
        Params p = tune (0, 0.0f);
        p.isolate = 0.55f; p.airDb = 1.0f;
        band (p, 0, 130, 0); band (p, 1, 180, -2.0f, 0.7f); band (p, 2, 400, -3.0f, 0.9f);
        band (p, 3, 1800, 2.0f, 1.0f); band (p, 4, 4000, 1.5f, 0.9f); band (p, 5, 9000, 3.0f, 0.7f);
        p.comp = 0.85f; p.enhance = 0.55f; p.grit = 0.60f; p.soothe = 0.60f; p.deess = 0.50f;
        p.chorus = 0.35f; p.chorusRate = 1.1f; p.flange = 0.30f; p.flangeRate = 0.30f; p.flangeFb = 0.55f;
        p.space = 0.35f; p.spaceSize = 0.75f; p.width = 1.50f; p.outputDb = 0.5f;
        v.push_back ({ "Bleood Mode", 0, p });
    }
    {   // raspy, aggressive rage: hard tune, bright and loud, some dirt
        Params p = tune (0, 0.05f);
        p.isolate = 0.55f; p.airDb = 1.5f;
        band (p, 0, 120, 0); band (p, 1, 160, -1.0f, 0.7f); band (p, 2, 320, -2.5f, 1.0f);
        band (p, 3, 2200, 2.0f, 1.0f); band (p, 4, 5500, 2.0f, 1.0f); band (p, 5, 12000, 5.0f, 0.7f);
        p.comp = 0.80f; p.enhance = 0.65f; p.grit = 0.40f; p.soothe = 0.60f; p.deess = 0.60f;
        p.chorus = 0.20f; p.chorusRate = 0.8f; p.flange = 0.10f; p.flangeRate = 0.2f; p.flangeFb = 0.4f;
        p.space = 0.12f; p.spaceSize = 0.5f; p.width = 1.30f; p.outputDb = -1.0f;
        v.push_back ({ "Ken Carson Mode", 0, p });
    }
    {   // baby voice: pitched up, thin low end, bright and glassy
        Params p = tune (0, 0.10f, 1.0f, 2.0f);
        p.isolate = 0.5f; p.airDb = 1.0f;
        band (p, 0, 150, 0); band (p, 1, 200, -3.0f, 0.7f); band (p, 2, 450, -2.0f, 1.0f);
        band (p, 3, 1600, 1.5f, 1.0f); band (p, 4, 3500, 3.0f, 0.9f); band (p, 5, 11000, 4.0f, 0.7f);
        p.comp = 0.70f; p.enhance = 0.60f; p.grit = 0.15f; p.soothe = 0.55f; p.deess = 0.55f;
        p.chorus = 0.20f; p.chorusRate = 0.8f; p.space = 0.10f; p.spaceSize = 0.4f; p.width = 1.25f;
        v.push_back ({ "Carti Mode (Baby Voice)", 0, p });
    }
    {   // vamp: deep, screamy mids, blown out with a dark flange
        Params p = tune (0, 0.0f);
        p.isolate = 0.55f;
        band (p, 0, 110, 0); band (p, 1, 140, 2.0f, 0.7f); band (p, 2, 350, -2.0f, 1.0f);
        band (p, 3, 2000, 2.5f, 1.2f); band (p, 4, 5000, 1.0f, 1.0f); band (p, 5, 10000, 2.0f, 0.7f);
        p.comp = 0.90f; p.enhance = 0.50f; p.grit = 0.55f; p.soothe = 0.60f; p.deess = 0.55f;
        p.chorus = 0.15f; p.flange = 0.15f; p.flangeRate = 0.2f; p.flangeFb = 0.4f;
        p.space = 0.15f; p.spaceSize = 0.6f; p.width = 1.20f; p.outputDb = 0.0f;
        v.push_back ({ "Carti Mode (Vamp)", 0, p });
    }
    {   // blown-out rage: max comp, heavy grit, forward honky mids
        Params p = tune (0, 0.0f);
        p.isolate = 0.6f; p.bodyDb = 0.0f;
        band (p, 0, 140, 0); band (p, 1, 180, -1.0f, 0.7f); band (p, 2, 400, -2.0f, 1.0f);
        band (p, 3, 1500, 3.0f, 0.8f); band (p, 4, 3500, 2.0f, 1.0f); band (p, 5, 10000, 2.0f, 0.7f);
        p.comp = 0.92f; p.enhance = 0.55f; p.grit = 0.75f; p.soothe = 0.65f; p.deess = 0.60f;
        p.chorus = 0.10f; p.flange = 0.05f; p.space = 0.08f; p.spaceSize = 0.4f; p.width = 1.20f; p.outputDb = 0.0f;
        v.push_back ({ "Che Mode", 0, p });
    }
    {   // hard & dark (updated Osamason style with v2 EQ + texture)
        Params p = tune (0, 0.0f);
        p.isolate = 0.55f; p.bodyDb = 1.5f;
        band (p, 0, 110, 0); band (p, 1, 150, 0.0f, 0.7f); band (p, 2, 300, -2.0f, 1.0f);
        band (p, 3, 1700, 1.5f, 1.0f); band (p, 4, 4500, 1.5f, 1.0f); band (p, 5, 10000, 3.0f, 0.7f);
        p.comp = 0.75f; p.enhance = 0.50f; p.grit = 0.45f; p.soothe = 0.50f; p.deess = 0.50f;
        p.chorus = 0.12f; p.flange = 0.12f; p.flangeRate = 0.15f; p.flangeFb = 0.5f; p.space = 0.10f; p.width = 1.25f; p.outputDb = -1.0f;
        v.push_back ({ "Osamason Mode (v2)", 0, p });
    }
    {   // melodic rage (updated rexv2 style)
        Params p = tune (0, 0.10f);
        p.isolate = 0.5f;
        band (p, 0, 120, 0); band (p, 1, 160, -1.0f, 0.7f); band (p, 2, 330, -2.0f, 1.0f);
        band (p, 3, 2000, 1.0f, 1.0f); band (p, 4, 5000, 2.0f, 0.9f); band (p, 5, 11000, 4.5f, 0.7f);
        p.comp = 0.70f; p.enhance = 0.60f; p.grit = 0.25f; p.soothe = 0.55f; p.deess = 0.55f;
        p.chorus = 0.22f; p.space = 0.15f; p.spaceSize = 0.55f; p.width = 1.35f;
        v.push_back ({ "rexv2 Mode (v2)", 0, p });
    }

    // ------------------------------------------------------------ V1 CLASSICS (unchanged sound)
    //                                       retune hum  amt   iso   body  air  comp  enh   grit  sooth deess width  out
    v.push_back ({ "Osamason Style - Hard & Dark",    1, v1 ( 0, .00f, 1, .55f,  1.5f, 3.0f, .75f, .50f, .45f, .50f, .50f, 1.25f, -1.0f) });
    v.push_back ({ "rexv2 Style - Melodic Rage",      1, v1 ( 0, .10f, 1, .50f,  0.5f, 4.5f, .70f, .60f, .25f, .55f, .55f, 1.35f, -0.5f) });
    v.push_back ({ "KRBY Style - Bright Melodic",     1, v1 ( 4, .15f, 1, .45f, -0.5f, 5.5f, .60f, .65f, .10f, .55f, .50f, 1.30f,  0.0f) });
    v.push_back ({ "boolymon Style - Bouncy Clean",   1, v1 ( 8, .20f, 1, .45f,  0.0f, 3.5f, .55f, .50f, .05f, .45f, .45f, 1.15f,  0.0f) });
    v.push_back ({ "Che Style - Blown Out Rage",      1, v1 ( 0, .00f, 1, .60f,  2.0f, 3.0f, .90f, .55f, .70f, .60f, .60f, 1.20f, -2.0f) });
    v.push_back ({ "Robot Max (T-Pain hard)",         1, v1 ( 0, .00f, 1, .40f,  0.0f, 3.0f, .55f, .45f, .00f, .45f, .45f, 1.10f,  0.0f) });
    v.push_back ({ "Natural Tune (barely there)",     1, v1 (60, .65f, .8f, .35f, 0.0f, 1.5f, .35f, .25f, .00f, .35f, .35f, 1.00f,  0.0f) });
    v.push_back ({ "Ad-libs (wide & tucked)",         1, v1 ( 0, .05f, 1, .60f, -2.0f, 4.0f, .70f, .55f, .20f, .60f, .60f, 1.80f, -4.0f) });
    return v;
}
} // namespace presetdetail

inline const std::vector<NetPreset>& netPresets()
{
    static const std::vector<NetPreset> list = presetdetail::build();
    return list;
}
