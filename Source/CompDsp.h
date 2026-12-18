#pragma once
#include <cmath>
#include <algorithm>

// Compressor feed-forward, detector de pico com ganho suavizado no dominio de dB
// (Giannoulis, Massberg & Reiss, "Digital Dynamic Range Compressor Design", JAES 2012).
namespace mncomp
{
// Curva estatica com knee suave: entrada em dB -> saida em dB
inline double staticCurve (double x, double thr, double ratio, double knee)
{
    const double d = x - thr;
    if (knee > 0.0 && std::abs (d) * 2.0 <= knee)
    {
        const double t = d + knee * 0.5;
        return x + (1.0 / ratio - 1.0) * t * t / (2.0 * knee);
    }
    return d > 0.0 ? thr + d / ratio : x;
}

// Reducao de ganho (dB, <= 0) para uma entrada em dB
inline double gainReduction (double x, double thr, double ratio, double knee)
{
    return staticCurve (x, thr, ratio, knee) - x;
}

// Ganho de compensacao automatica: metade da reducao que um sinal em 0 dBFS sofreria.
// Repoe o volume percebido sem fazer o sinal pular para o pico.
inline double autoMakeup (double thr, double ratio, double knee)
{
    return -0.5 * gainReduction (0.0, thr, ratio, knee);
}

inline double timeCoeff (double ms, double sampleRate)
{
    return std::exp (-1.0 / (std::max (ms, 0.01) * 0.001 * sampleRate));
}
} // namespace mncomp
