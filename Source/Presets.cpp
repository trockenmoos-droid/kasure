// KASURE — factory presets "by trockenmoos"
#include "PluginProcessor.h"

namespace ks
{
const std::vector<FactoryPreset>& factoryPresets()
{
    using namespace pid;
    // material: 0 Holz, 1 Papier, 2 Metall, 3 Glas     ftype: 0 TP, 1 BP, 2 HP     model: 0 Modal .. 1 Saite
    static const std::vector<FactoryPreset> p = {
        // ---- Erste Striche -------------------------------------------------------
        { "Erster Strich", "Erste Striche", {} },
        { "Nasser Bogen", "Erste Striche", { { wet, 0.85f }, { model, 1.0f }, { material, 2 }, { speed, 0.4f }, { press, 0.55f },
                                             { att, 0.18f }, { rel, 0.6f }, { inharm, 0.1f }, { mix, 0.3f } } },
        { "Kasure", "Erste Striche", { { wet, 0.15f }, { bristles, 14 }, { model, 0.35f }, { material, 2 }, { speed, 0.6f },
                                       { fiber, 0.55f }, { accent, 0.6f }, { rel, 0.5f }, { mix, 0.3f } } },
        { "Halb trocken", "Erste Striche", { { wet, 0.45f }, { bristles, 11 }, { model, 0.6f }, { material, 2 }, { speed, 0.5f },
                                             { fiber, 0.4f }, { velWet, 0.9f }, { mix, 0.28f } } },
        // ---- Holz ------------------------------------------------------------------
        { "Moosholz", "Holz", { { material, 0 }, { wet, 0.6f }, { model, 0.0f }, { damp, 0.4f }, { speed, 0.35f },
                                { att, 0.02f }, { rel, 0.4f }, { pos, 0.22f }, { mix, 0.3f }, { cutoff, 9000 } } },
        { "Bambus nass", "Holz", { { material, 0 }, { wet, 0.9f }, { model, 0.7f }, { damp, 0.35f }, { speed, 0.45f },
                                   { att, 0.12f }, { rel, 0.7f }, { pos, 0.15f }, { mix, 0.35f } } },
        { U ("Trockene Föhre"), "Holz", { { material, 0 }, { wet, 0.12f }, { bristles, 16 }, { model, 0.25f }, { damp, 0.45f },
                                         { speed, 0.7f }, { fiber, 0.6f }, { accent, 0.7f }, { rel, 0.25f }, { mix, 0.22f } } },
        { "Holzschnitt", "Holz", { { material, 0 }, { wet, 0.3f }, { bristles, 6 }, { press, 0.8f }, { att, 0.003f }, { accent, 1.0f },
                                   { pull, -0.9f }, { rel, 0.08f }, { damp, 0.6f }, { mix, 0.2f } } },
        // ---- Papier ----------------------------------------------------------------
        { "Reispapier", "Papier", { { material, 1 }, { wet, 0.35f }, { bristles, 18 }, { speed, 0.55f }, { fiber, 0.7f }, { damp, 0.3f },
                                    { model, 0.2f }, { rel, 0.5f }, { mix, 0.35f }, { room, 0.5f } } },
        { U ("Büttenrand"), "Papier", { { material, 1 }, { wet, 0.2f }, { bristles, 22 }, { speed, 0.8f }, { fiber, 0.85f }, { damp, 0.2f },
                                       { press, 0.7f }, { rel, 0.3f }, { mix, 0.25f } } },
        { "Papiertrommel", "Papier", { { material, 1 }, { wet, 0.7f }, { bristles, 4 }, { speed, 0.3f }, { fiber, 0.2f }, { damp, 0.0f },
                                       { att, 0.002f }, { accent, 1.0f }, { pull, -1.0f }, { rel, 0.05f }, { inharm, 0.5f }, { mix, 0.25f } } },
        { "Papier im Wind", "Papier", { { material, 1 }, { wet, 0.4f }, { bristles, 24 }, { speed, 0.25f }, { fiber, 0.9f }, { damp, 0.15f },
                                        { att, 1.2f }, { rel, 2.5f }, { pull, 0.4f }, { mix, 0.55f }, { room, 0.85f }, { ftype, 1 },
                                        { cutoff, 2400 }, { reso, 0.25f } } },
        // ---- Metall ----------------------------------------------------------------
        { "Kupferdraht", "Metall", { { material, 2 }, { wet, 0.75f }, { model, 1.0f }, { speed, 0.35f }, { press, 0.5f }, { damp, 0.45f },
                                     { att, 0.25f }, { rel, 1.2f }, { inharm, 0.15f }, { mix, 0.35f } } },
        { "Tuschestein", "Metall", { { material, 2 }, { wet, 0.6f }, { model, 0.0f }, { damp, 0.65f }, { inharm, 0.7f }, { att, 0.01f },
                                     { accent, 0.8f }, { pull, -0.6f }, { rel, 1.5f }, { pos, 0.12f }, { mix, 0.35f } } },
        { "Saitenreiben", "Metall", { { material, 2 }, { wet, 0.25f }, { bristles, 12 }, { model, 0.9f }, { speed, 0.55f },
                                      { fiber, 0.45f }, { damp, 0.5f }, { rel, 0.6f }, { mix, 0.3f } } },
        { "Klangschale Eisen", "Metall", { { material, 2 }, { wet, 0.8f }, { model, 0.15f }, { damp, 0.85f }, { inharm, 1.0f },
                                           { speed, 0.2f }, { att, 0.6f }, { rel, 3.5f }, { mix, 0.45f }, { room, 0.8f } } },
        // ---- Glas ------------------------------------------------------------------
        { "Glasrand", "Glas", { { material, 3 }, { wet, 0.85f }, { model, 0.0f }, { speed, 0.25f }, { press, 0.45f }, { damp, 0.55f },
                                { att, 0.5f }, { rel, 2.0f }, { mix, 0.45f }, { room, 0.8f } } },
        { "Eisblumen", "Glas", { { material, 3 }, { wet, 0.1f }, { bristles, 20 }, { speed, 0.75f }, { fiber, 0.5f }, { damp, 0.6f },
                                 { accent, 0.5f }, { rel, 1.2f }, { mix, 0.5f }, { room, 0.85f } } },
        { "Glassaite", "Glas", { { material, 3 }, { wet, 0.7f }, { model, 1.0f }, { inharm, 0.6f }, { speed, 0.4f }, { damp, 0.5f },
                                 { att, 0.3f }, { rel, 1.5f }, { mix, 0.4f } } },
        // ---- Trocknend ---------------------------------------------------------------
        { "Tusche trocknet", "Trocknend", { { wet, 0.95f }, { dryOn, 1 }, { dryTime, 8.0f }, { model, 0.5f }, { material, 2 },
                                            { speed, 0.45f }, { fiber, 0.5f }, { bristles, 12 }, { rel, 1.0f }, { mix, 0.35f } } },
        { "Langer Atem", "Trocknend", { { wet, 1.0f }, { dryOn, 1 }, { dryTime, 20.0f }, { model, 0.8f }, { material, 0 }, { speed, 0.3f },
                                        { att, 1.0f }, { rel, 2.5f }, { fiber, 0.4f }, { mix, 0.45f }, { room, 0.8f } } },
        { "Letzter Tropfen", "Trocknend", { { wet, 0.8f }, { dryOn, 1 }, { dryTime, 3.0f }, { material, 3 }, { model, 0.2f },
                                            { speed, 0.55f }, { bristles, 16 }, { fiber, 0.55f }, { rel, 1.5f }, { mix, 0.45f } } },
        { "Flechte auf Granit", "Trocknend", { { wet, 0.6f }, { dryOn, 1 }, { dryTime, 5.0f }, { material, 1 }, { model, 0.4f },
                                               { bristles, 20 }, { speed, 0.65f }, { fiber, 0.8f }, { damp, 0.35f }, { rel, 0.8f },
                                               { ftype, 2 }, { cutoff, 220 }, { mix, 0.35f } } },
    };
    return p;
}
}
