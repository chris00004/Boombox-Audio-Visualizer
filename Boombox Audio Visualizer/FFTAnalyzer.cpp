#include "FFTAnalyzer.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

FFTAnalyzer::FFTAnalyzer(int fftSize)
    : fftSize(fftSize)
{
    //reserve memory for input, frequency bins, and magnitudes
    fftInput.resize(fftSize);
    fftOutput.resize(fftSize / 2 + 1);
    magnitudeSpectrum.resize(fftSize / 2 + 1);

    //create kiss fft configuration
    fftConfig = kiss_fftr_alloc(fftSize, 0, nullptr, nullptr);
}

FFTAnalyzer::~FFTAnalyzer()
{
    if (fftConfig)
        kiss_fftr_free(fftConfig);
}

void FFTAnalyzer::processSamples(const std::vector<float>& samples)
{
    //read sample for latest audio
    size_t start = samples.size() >= fftSize ? samples.size() - fftSize : 0;

    // fill fft input buffer, pad with zeros if not enough samples
    for (int i = 0; i < fftSize; i++)
        fftInput[i] = (start + i < samples.size()) ? samples[start + i] : 0.0f;

    // run real-to-complex fft
    kiss_fftr(fftConfig, fftInput.data(), fftOutput.data());

    // compute magnitude for each frequency bin
    for (int i = 0; i <= fftSize / 2; i++)
    {
        magnitudeSpectrum[i] = std::sqrt(
            fftOutput[i].r * fftOutput[i].r +
            fftOutput[i].i * fftOutput[i].i
        );
    }
}

float FFTAnalyzer::getDominantFrequency(int sampleRate) const
{
    //find bin with the highest magnitude
    int maxBin = std::distance(
        magnitudeSpectrum.begin(),
        std::max_element(magnitudeSpectrum.begin(),
            magnitudeSpectrum.end())
    );

    //convert bin index to hz
    return maxBin * sampleRate / fftSize;
}
