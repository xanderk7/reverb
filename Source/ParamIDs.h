#pragma once

// Centralised parameter ID strings, shared between the processor, the
// editor and the factory preset table so that none of them can drift
// out of sync with each other.
namespace ParamIDs
{
    static constexpr const char* threshold  = "threshold";
    static constexpr const char* makeup     = "makeup";
    static constexpr const char* attack     = "attack";
    static constexpr const char* release    = "release";
    static constexpr const char* ratio      = "ratio";
    static constexpr const char* detector   = "detector";
    static constexpr const char* knee       = "knee";
    static constexpr const char* scHpf      = "scHpf";
    static constexpr const char* mix        = "mix";
    static constexpr const char* saturation = "saturation";
    static constexpr const char* bypass     = "bypass";
    static constexpr const char* power      = "power";
}
