// The singing manners' whole-song numbers: written by tools/singerstyles.py from singer/manners/*.manner. Not edited
// by hand. (SingerDesign.md 9.2; 17 step 5.)
#pragma once

#include <utility>

#include "sing_latam.h"

namespace pajupilli {

// The Latin American manners (src/sing_latam.h LatamManner): kind, name, level dB, range, air, adduct, larynx cm,
// release s, near dB.
inline const LatamManner kLatamManners[] = {
    {LatamKind::kBossa, "bossa nova", -9.0f, 0.3f, 0.35f, 1.0f, -0.5f, 0.22f, 8.0f},
    {LatamKind::kSamba, "samba", -1.5f, 0.75f, 0.0f, 0.95f, -0.5f, 0.2f, 2.0f},
    {LatamKind::kBolero, "bolero", -3.5f, 0.8f, 0.12f, 1.0f, -0.3f, 0.45f, 4.0f},
    {LatamKind::kRanchera, "ranchera", 2.5f, 1.2f, 0.0f, 0.93f, -0.2f, 0.3f, 0.0f},
    {LatamKind::kTango, "tango canción", 0.0f, 1.45f, 0.0f, 0.95f, -0.3f, 0.25f, 2.0f},
    {LatamKind::kHuayno, "huayno", 1.0f, 0.8f, 0.0f, 0.88f, -0.7f, 0.18f, 0.0f},
    {LatamKind::kYaravi, "yaraví", -4.0f, 0.7f, 0.1f, 1.0f, -0.4f, 0.5f, 2.0f},
};

// What PJ_SINGER_MANNER may call each.
inline const std::pair<const char*, LatamKind> kLatamNames[] = {
    {"bossa", LatamKind::kBossa},
    {"bossa nova", LatamKind::kBossa},
    {"bossanova", LatamKind::kBossa},
    {"samba", LatamKind::kSamba},
    {"mpb", LatamKind::kSamba},
    {"bolero", LatamKind::kBolero},
    {"ranchera", LatamKind::kRanchera},
    {"mariachi", LatamKind::kRanchera},
    {"tango", LatamKind::kTango},
    {"huayno", LatamKind::kHuayno},
    {"andean", LatamKind::kHuayno},
    {"yaravi", LatamKind::kYaravi},
    {"yaraví", LatamKind::kYaravi},
};

}  // namespace pajupilli
