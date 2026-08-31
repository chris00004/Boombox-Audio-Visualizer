#include "AudioSystem.h"
#include "FFTAnalyzer.h"
#include <iostream>
#include <cmath>
#include <mutex>
#include <deque>

AudioSystem::AudioSystem()
    : stream(nullptr), audioChannels(0), sampleRate(0), keepPlaying(false), audioPos(0)
{
    Pa_Initialize();
}

AudioSystem::~AudioSystem()
{
    stop();
    Pa_Terminate();
}

bool AudioSystem::loadWav(const std::string& filename)
{
    SF_INFO sfinfo{};
    SNDFILE* file = sf_open(filename.c_str(), SFM_READ, &sfinfo);

    //load failsafe
    if (!file)
    {
        std::cerr << "Failed to open WAV: " << filename << "\n";
        return false;
    }

    //set up channels & samplerate
    audioChannels = sfinfo.channels;
    sampleRate = sfinfo.samplerate;

    //read-in audio data
    audioBuffer.resize(sfinfo.frames * audioChannels);
    sf_read_float(file, audioBuffer.data(), audioBuffer.size());
    sf_close(file);

    std::cout << "Loaded WAV: " << audioChannels << " channels, " << sampleRate << " Hz\n";

    return true;
}

void AudioSystem::play(bool looping)
{
    //play only if audio loaded
    if (audioBuffer.empty()) return;

    stop();
    keepPlaying = true;

    audioThread = std::thread([this, looping]()
        {
            do
            {
                audioPos = 0;

                PaError err = Pa_OpenDefaultStream(
                    &stream,
                    0,
                    audioChannels,
                    paFloat32,
                    sampleRate,
                    256,
                    nullptr,
                    nullptr
                );

                if (err != paNoError)
                {
                    std::cerr << "PA open error: " << Pa_GetErrorText(err) << "\n";
                    return;
                }

                //open audio stream for reading
                Pa_StartStream(stream);

                size_t totalFrames = audioBuffer.size() / audioChannels;

                while (audioPos < totalFrames && keepPlaying)
                {
                    size_t framesLeft = totalFrames - audioPos;
                    size_t framesToWrite = std::min<size_t>(256, framesLeft);

                    const float* src = &audioBuffer[audioPos * audioChannels];

                    //read raw amplitude
                    {
                        float peak = 0.0f;
                        size_t sampleCount = framesToWrite * audioChannels;

                        //find largest peak
                        for (size_t i = 0; i < sampleCount; i++)
                        {
                            float v = fabs(src[i]);
                            if (v > peak) peak = v;
                        }

                        //store amplitude value
                        amplitude.store(peak);
                    }

                    err = Pa_WriteStream(stream, src, framesToWrite);
                    if (err && err != paOutputUnderflowed)
                    {
                        std::cerr << "PA write error: " << Pa_GetErrorText(err) << "\n";
                        break;
                    }

                    //safely push samples into sampleBuffer
                    {
                        std::lock_guard<std::mutex> lock(sampleMutex);
                        for (size_t i = 0; i < framesToWrite; i++)
                        {
                            sampleBuffer.push_back(src[i * audioChannels]); // left channel
                            if (sampleBuffer.size() > 4096)
                                sampleBuffer.pop_front();
                        }
                    }

                    audioPos += framesToWrite;
                }

                //close audio stream
                Pa_StopStream(stream);
                Pa_CloseStream(stream);
                stream = nullptr;

            } while (looping && keepPlaying);
        });
}

void AudioSystem::stop()
{
    keepPlaying = false;

    if (audioThread.joinable()) audioThread.join();

    if (stream)
    {
        Pa_AbortStream(stream);
        Pa_CloseStream(stream);
        stream = nullptr;
    }
}

std::vector<float> AudioSystem::getFFTWindow()
{
    const int windowSize = 1024;
    std::vector<float> window;
    window.reserve(windowSize);

    std::lock_guard<std::mutex> lock(sampleMutex);

    if (sampleBuffer.size() < windowSize)
        return window;

    int start = sampleBuffer.size() - windowSize;
    for (int i = start; i < start + windowSize; i++)
        window.push_back(sampleBuffer[i]);

    return window;
}

float AudioSystem::getSmoothedAmplitude()
{
    // peak amplitude from audio thread
    float raw = getRawAmplitude();   

    // how fast it rises on a new peak
    float attack = 0.6f;          

    // how slow it falls when volume drops
    float release = 0.1f;             

    if (raw > smoothedAmplitude)
        return smoothedAmplitude = smoothedAmplitude * (1 - attack) + raw * attack;
    else
        return smoothedAmplitude = smoothedAmplitude * (1 - release) + raw * release;
}

float AudioSystem::getFrequency(FFTAnalyzer& fft)
{
    //process FFT window
    std::vector<float> window = getFFTWindow();
    fft.processSamples(window);
    
    //return dominant freq. value
    return fft.getDominantFrequency(getSampleRate());
}

float AudioSystem::getSmoothedFrequency(float frequency, float alpha)
{
    //smooth freq. to avoid large spikes for animation
    smoothedFrequency = alpha * frequency + (1 - alpha) * smoothedFrequency;
    return smoothedFrequency;
}

float AudioSystem::getCompressedFrequency(float smoothFreq)
{
    //log compress frequency to decrease massive hz range
    return log10f(smoothFreq + 1.0f);
}
