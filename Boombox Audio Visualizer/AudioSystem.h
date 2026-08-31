#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <deque>

#include "portaudio.h"
#include "FFTAnalyzer.h"
#include "sndfile.h"

class AudioSystem {
private:
    //audio stored here
    std::vector<float> audioBuffer;

    int audioChannels = 0;
    int sampleRate = 0;

    PaStream* stream = nullptr;
    std::thread audioThread;

    //audio thread variables
    size_t audioPos = 0;
    std::atomic<bool> keepPlaying = false;
    bool loopAudio = false;
    std::atomic<float> amplitude = 0.0f;

    //thread safe sample variables
    std::deque<float> sampleBuffer;
    std::mutex sampleMutex;
    size_t maxSampleHistory = 44100; // ~1 sec at 44.1kHz

    //amplitude & frequency
    float smoothedAmplitude = 0.0f;
    float smoothedFrequency = 0.0f;
    float lastAmplitude = 0.0f;
    float threshold = 0.18f;
public:
    AudioSystem();
    ~AudioSystem();

    //WAV loading
    bool loadWav(const std::string& filename);

    //playback
    void play(bool looping);
    void stop();

    //frequency reading
    std::vector<float> getFFTWindow();
    float getFrequency(FFTAnalyzer& fft);
    float getSmoothedFrequency(float frequency, float alpha);
    float getCompressedFrequency(float smoothFreq);
    
    int getSampleRate() const { return sampleRate; }
    int getChannels() const { return audioChannels; }
    const std::vector<float>& getAudioBuffer() const { return audioBuffer; }
    float getRawAmplitude() const { return amplitude.load(); }
    float getSmoothedAmplitude();
};
