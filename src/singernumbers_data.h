// The traditions' whole-song numbers: written by tools/singerstyles.py from singer/manners/*.numbers. Not edited by
// hand. Each is the default of the knob of its name. (SingerDesign.md 9.2; 17 step 5.)
#pragma once

namespace pajupilli {
namespace mannerv {

// src/sing_african.cc
inline constexpr double PJ_CHOIR_MANNER_LOUD = 90;
inline constexpr double PJ_CHOIR_MANNER_LEAD_DB = 2.0;
inline constexpr double PJ_CHOIR_MANNER_AHEAD_MS = 25;
inline constexpr double PJ_CHOIR_MANNER_SWELL = 0.15;
inline constexpr double PJ_CHOIR_MANNER_VIB_ISICATHAMIYA = 0.12;
inline constexpr double PJ_CHOIR_MANNER_VIB_MBUBE = 0.25;
inline constexpr double PJ_CHOIR_MANNER_VIB_MAKWAYA = 0.35;
inline constexpr double PJ_CHOIR_MANNER_LEVEL_ISICATHAMIYA = -0.35;
inline constexpr double PJ_CHOIR_MANNER_LEVEL_MBUBE = 0.15;
inline constexpr double PJ_CHOIR_MANNER_LEVEL_MAKWAYA = 0.08;
inline constexpr double PJ_CHOIR_MANNER_BASS_DB_MEN = 7.8;
inline constexpr double PJ_CHOIR_MANNER_BASS_DB_MAKWAYA = 1.5;

// src/sing_finnic.cc
inline constexpr double PJ_SINGER_RUNO_EVEN = 0.3;
inline constexpr double PJ_SINGER_TANGO_VIB_MIN = 0.7;
inline constexpr double PJ_SINGER_TANGO_VIB_AT = 0.45;
inline constexpr double PJ_SINGER_TANGO_VIB = 0.75;
inline constexpr double PJ_SINGER_RUNO_RISE = 0.55;
inline constexpr double PJ_SINGER_RUNO_FALL = 0.3;
inline constexpr double PJ_SINGER_RUNO_FIRST = 0.62;

// src/sing_hindustani.cc
inline constexpr double PJ_SINGER_HIND_LAG_MS = 40;
inline constexpr double PJ_SINGER_KAN_MS = 80;
inline constexpr double PJ_SINGER_GAMAK_C = 110;
inline constexpr double PJ_SINGER_HIND_JOIN_MS = 90;

// src/sing_iberia.cc
inline constexpr double PJ_CANTE_ORN_MS = 125;
inline constexpr double PJ_CANTE_SPIN = 0.6;
inline constexpr double PJ_CANTE_SECOND_C = 25;
inline constexpr double PJ_CANTE_UNSTABLE_C = 20;
inline constexpr double PJ_CANTE_THIRD_C = 35;
inline constexpr double PJ_CANTE_THIRD_MAJ_C = -20;
inline constexpr double PJ_CANTE_WOBBLE_C = 40;
inline constexpr double PJ_CANTE_WOBBLE_HZ = 4.3;
inline constexpr double PJ_CANTE_ADDUCT = 0.82;
inline constexpr double PJ_CANTE_PRESS_DB = 2;
inline constexpr double PJ_CANTE_PULSE_DB = 5;
inline constexpr double PJ_CANTE_FLOAT_MS = 70;
inline constexpr double PJ_CANTE_LIBRE = 0.3;
inline constexpr double PJ_CANTE_LARYNX = -0.5;
inline constexpr double PJ_FADO_ESTILAR = 0.3;
inline constexpr double PJ_FADO_ESTILAR_MS = 160;
inline constexpr double PJ_FADO_VOLTA = 0.35;
inline constexpr double PJ_FADO_VOLTA_MS = 85;
inline constexpr double PJ_FADO_LONG_S = 1.2;
inline constexpr double PJ_FADO_VIB = 1.6;
inline constexpr double PJ_FADO_VIB_HZ = 6.4;
inline constexpr double PJ_FADO_VIB_AT = 0.4;
inline constexpr double PJ_FADO_SWELL = 0.28;
inline constexpr double PJ_FADO_SCOOP_C = 110;
inline constexpr double PJ_FADO_SCOOP_MS = 130;
inline constexpr double PJ_FADO_SCOOP = 0.45;
inline constexpr double PJ_FADO_WHISPER = 0.22;
inline constexpr double PJ_FADO_WHISPER_DB = 4;
inline constexpr double PJ_FADO_PEAK = 0.85;
inline constexpr double PJ_FADO_RIT_MS = 140;
inline constexpr double PJ_FADO_FERMATA = 0.25;
inline constexpr double PJ_FADO_VOLTA_APART = 2.5;

// src/sing_japan.cc
inline constexpr double PJ_JA_YURI_C = 70;
inline constexpr double PJ_JA_YURI_HZ = 3.6;
inline constexpr double PJ_JA_SOB_C = 120;
inline constexpr double PJ_JA_MINYO_VIB = 0.15;
inline constexpr double PJ_JA_ENKA_VIB_REST = 0.6;
inline constexpr double PJ_JA_ENKA_VIB_C = 70;
inline constexpr double PJ_JA_ENKA_VIB_HZ = 5.0;
inline constexpr double PJ_JA_ENKA_VIB_DELAY = 0.4;
inline constexpr double PJ_JA_KOBUSHI_GLIDE_MS = 24;
inline constexpr double PJ_JA_LEAD_MS = 10;
inline constexpr double PJ_JA_KNOT_DB = -2.5;
inline constexpr double PJ_JA_KNOT_MS = 30;
inline constexpr double PJ_JA_SOB_DB = 3;

// src/sing_russian.cc
inline constexpr double PJ_RU_CHOIR_VIB = 0.35;
inline constexpr double PJ_RU_BASS_VIB = 0.5;
inline constexpr double PJ_RU_OKTAVIST_VIB = 0.3;
inline constexpr double PJ_RU_CHOIR_LARYNX = 0.4;
inline constexpr double PJ_RU_OKTAVIST_LARYNX = 0.6;
inline constexpr double PJ_RU_SWELL = 0.3;
inline constexpr double PJ_RU_ROMANCE_LARYNX = 0.3;
inline constexpr double PJ_RU_SWELL_S = 1.5;

// src/sing_soul.cc
inline constexpr double PJ_SOUL_CHOIR_BACKBEAT = 14;
inline constexpr double PJ_SOUL_CHOIR_RISE = 5;
inline constexpr double PJ_SOUL_LEAD_RISE = 4;
inline constexpr double PJ_SINGER_BLUE_THIRD_C = 40;
inline constexpr double PJ_SINGER_BLUE_SEVENTH_C = 31;
inline constexpr double PJ_SINGER_BLUE_FIFTH_C = 45;
inline constexpr double PJ_SINGER_SQUALL_DB = 2.5;
inline constexpr double PJ_SINGER_RUN_UP = 0.18;
inline constexpr double PJ_SINGER_RUN_DOWN = 0.06;
inline constexpr double PJ_SINGER_RUN_PEAK = 0.7;
inline constexpr double PJ_SINGER_BREATH_HIT_DB = 6;

// src/sing_tarab.cc
inline constexpr double PJ_TARAB_LEADING_C = 10;
inline constexpr double PJ_TARAB_ORN_AFTER_CS = 500;
inline constexpr double PJ_TARAB_VIB_C = 14;
inline constexpr double PJ_TARAB_VIB_HZ = 6.4;

// src/sing_westafrican.cc
inline constexpr double PJ_JELI_START_DB = 3;
inline constexpr double PJ_JELI_END_DB = 5;
inline constexpr double PJ_JELI_MORDENT = 0.25;
inline constexpr double PJ_JELI_FALL_CENTS = 150;
inline constexpr double PJ_YORUBA_LAG_MS = 30;
inline constexpr double PJ_WAF_TONE_BM = 0.5;
inline constexpr double PJ_WAF_TONE_CENTS = 90;
inline constexpr double PJ_WAF_TONE_RISE_MS = 140;
inline constexpr double PJ_WAF_TONE_FALL_MS = 100;
inline constexpr double PJ_JELI_SHAKE_CENTS = 9;
inline constexpr double PJ_JELI_SHAKE_HZ = 6.8;

}  // namespace mannerv
}  // namespace pajupilli
