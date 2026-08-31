#pragma once
#include <vector>
extern "C" {
#include "kiss_fft.h"
#include "kiss_fftr.h"
}

class FFTAnalyzer {
public:
    FFTAnalyzer(int fftSize);
    ~FFTAnalyzer();

    //feed in window of samples
    void processSamples(const std::vector<float>& samples);

    //returns the frequency of loudest bin
    float getDominantFrequency(int sampleRate) const;

    int getFFTSize() const { return fftSize; }

private:
    int fftSize;
    //real input
    std::vector<float> fftInput;   
    //complex output
    std::vector<kiss_fft_cpx> fftOutput;   
    //magnitudes
    std::vector<float> magnitudeSpectrum;  
    kiss_fftr_cfg fftConfig;                
};
