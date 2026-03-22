#pragma once

/* 
   @title     Audio Effects Processor Usermod (Guitar-Optimized)
   @file      usermod_audio_effects_processor.h
   @repo      https://github.com/cvrguitars/WLED
   @Authors   Cam van Ravens (cvrguitars@gmail.com)
   @license   Licensed under the EUPL-1.2 or later
   
   Purpose: Apply guitar effects (distortion, saturation, reverb) to audio samples
            BEFORE FFT processing, so lights react to effected guitar sound.
   
   This usermod hooks into the audio sample pipeline and applies:
   - Distortion / Soft Clipping
   - Simple Reverb (delay + feedback)
   - Amp Tone Coloring (optional EQ-like effect)
   
   Integration: call processAudioSamples() just after raw samples are collected,
                before FFT and other audio processing.
*/

#include "wled.h"


class AudioEffectsProcessor : public Usermod {
private:
  bool initDone = false;
  bool effectsEnabled = true;
  
  // Effect parameters (tunable via cfg.json or web)
  uint8_t distortionAmount = 80;      // 0-255: soft clipping curve intensity
  uint8_t distortionType = 0;         // 0=soft clip, 1=hard clip, 2=asymmetric
  uint8_t saturationGain = 60;        // 0-255: pre-distortion gain
  
  uint8_t reverbEnabled = 1;          // 0=off, 1=on
  uint8_t reverbDecay = 180;          // 0-255: feedback factor (~0.7 * decay/255)
  uint16_t reverbDelay = 100;         // delay in samples (1ms @ 48kHz ≈ 48 samples)
  
  uint8_t ampToneShaping = 50;        // 0-255: brightness / treble emphasis (0=dark, 127=flat, 255=bright)
  
  // Internal buffers for reverb
  static constexpr uint16_t MAX_DELAY_SAMPLES = 2400;  // ~50ms at 48kHz
  float reverbBuffer[MAX_DELAY_SAMPLES] = {0};
  uint16_t reverbWritePos = 0;
  
  // DC blocking filter state (to remove DC offset from effects)
  float dcBlockerState = 0.0f;
  static constexpr float DC_BLOCKER_COEFF = 0.995f;  // ~0.5Hz cutoff @ 48kHz
  
public:
  AudioEffectsProcessor() : Usermod("audio_effects_processor", false) {}
  
  void setup() {
    if (!enabled) return;
    memset(reverbBuffer, 0, sizeof(reverbBuffer));
    reverbWritePos = 0;
    initDone = true;
  }
  
  void loop() {
    // nothing to do in main loop - effects applied in processAudioSamples()
  }
  
  // Called by audioreactive after samples are collected, before FFT
  // Processes samples in-place
  void processAudioSamples(float *vReal, uint16_t samplesFFT) {
    if (!initDone || !effectsEnabled || vReal == nullptr) return;
    
    for (uint16_t i = 0; i < samplesFFT; i++) {
      float sample = vReal[i];
      
      // 1) Apply saturation + distortion
      sample = applySaturation(sample);
      sample = applyDistortion(sample);
      
      // 2) Apply reverb
      if (reverbEnabled) {
        sample = applyReverb(sample);
      }
      
      // 3) Apply tone shaping (EQ-like)
      sample = applyToneShaping(sample);
      
      // 4) DC blocker (remove any DC offset introduced by effects)
      sample = applyDCBlocker(sample);
      
      vReal[i] = sample;
    }
  }
  
  void addToJsonInfo(JsonObject &root) {
    JsonObject user = root["u"];
    if (user.isNull()) user = root.createNestedObject("u");
    if (!enabled) return;
    
    JsonArray arr = user.createNestedArray("Audio Effects");
    arr.add(String("Distortion: ") + String(distortionAmount));
    arr.add(String("Reverb: ") + String(reverbDecay));
    arr.add(String("Tone: ") + String(ampToneShaping));
  }
  
  void addToConfig(JsonObject &root) {
    Usermod::addToConfig(root);
    JsonObject top = root[FPSTR(_name)];
    
    top["enabled"] = enabled;
    top["distortionAmount"] = distortionAmount;
    top["distortionType"] = distortionType;
    top["saturationGain"] = saturationGain;
    top["reverbEnabled"] = reverbEnabled;
    top["reverbDecay"] = reverbDecay;
    top["reverbDelay"] = reverbDelay;
    top["ampToneShaping"] = ampToneShaping;
  }
  
  bool readFromConfig(JsonObject &root) {
    bool configComplete = Usermod::readFromConfig(root);
    JsonObject top = root[FPSTR(_name)];
    
    if (!top.isNull()) {
      configComplete &= getJsonValue(top["enabled"], enabled);
      configComplete &= getJsonValue(top["distortionAmount"], distortionAmount);
      configComplete &= getJsonValue(top["distortionType"], distortionType);
      configComplete &= getJsonValue(top["saturationGain"], saturationGain);
      configComplete &= getJsonValue(top["reverbEnabled"], reverbEnabled);
      configComplete &= getJsonValue(top["reverbDecay"], reverbDecay);
      configComplete &= getJsonValue(top["reverbDelay"], reverbDelay);
      configComplete &= getJsonValue(top["ampToneShaping"], ampToneShaping);
      
      // Constrain reverb delay to buffer size
      reverbDelay = constrain(reverbDelay, 1, MAX_DELAY_SAMPLES - 1);
    }
    return configComplete;
  }
  
  uint16_t getId() { return USERMOD_ID_UNSPECIFIED; }
  
  // Called from audio_reactive.h FFT task to apply effects
  void applyEffects(float *vReal, uint16_t samplesFFT) {
    processAudioSamples(vReal, samplesFFT);
  }
  
private:
  // Soft clipping function using a tanh-like curve
  // input range: typically -32768..32767 (int16 range) or -128..127 (normalized)
  float softClip(float x, float threshold) {
    if (x > threshold) {
      return threshold + (x - threshold) / (1.0f + (x - threshold) / threshold);
    } else if (x < -threshold) {
      return -threshold - (-x - threshold) / (1.0f + (-x - threshold) / threshold);
    }
    return x;
  }
  
  // Hard clipping (audio limiting)
  float hardClip(float x, float threshold) {
    return constrain(x, -threshold, threshold);
  }
  
  // Asymmetric clipping (like a diode clipper) - favors positive peaks
  float asymmetricClip(float x, float threshold) {
    if (x > threshold) {
      return threshold * 0.7f + (x - threshold) * 0.3f;  // gentle clip on positive
    } else if (x < -threshold * 1.5f) {
      return -threshold * 1.5f;  // harder clip on negative
    }
    return x;
  }
  
  float applySaturation(float sample) {
    // Apply pre-gain saturation (like driving an amp into clipping)
    float gain = 0.5f + (float(saturationGain) / 255.0f) * 2.5f;  // range 0.5 to 3.0x
    sample *= gain;
    
    // Soft limit to prevent excessive clipping
    return softClip(sample, 100.0f);
  }
  
  float applyDistortion(float sample) {
    if (distortionAmount < 10) return sample;  // threshold for effect visibility
    
    float curve = 1.0f + (float(distortionAmount) / 255.0f) * 3.0f;  // 1.0 to 4.0
    
    switch (distortionType) {
      case 1:
        return hardClip(sample, 80.0f / curve);
      case 2:
        return asymmetricClip(sample, 80.0f / curve);
      case 0:
      default:
        return softClip(sample, 80.0f / curve);
    }
  }
  
  float applyReverb(float sample) {
    // Simple delay-line reverb with feedback
    uint16_t readPos = (reverbWritePos - reverbDelay + MAX_DELAY_SAMPLES) % MAX_DELAY_SAMPLES;
    
    float delayed = reverbBuffer[readPos];
    float feedback = (float(reverbDecay) / 255.0f) * 0.8f;  // 0.0 to 0.8
    
    // Mix dry + delayed (with feedback)
    float reverbOut = sample + delayed * feedback;
    
    // Write to buffer
    reverbBuffer[reverbWritePos] = reverbOut * 0.5f;  // scale down to prevent overflow
    reverbWritePos = (reverbWritePos + 1) % MAX_DELAY_SAMPLES;
    
    return sample * 0.6f + reverbOut * 0.4f;  // 60% dry, 40% reverb
  }
  
  float applyToneShaping(float sample) {
    // Simple tone shaping: bias samples toward mid/high frequencies
    // 0 = darker, 127 = neutral, 255 = brighter
    float tone = (float(ampToneShaping) - 127.0f) / 127.0f;  // -1.0 to 1.0
    
    if (tone > 0) {
      // Bright: boost harmonics via soft saturation
      sample *= (1.0f + tone * 0.3f);
      sample = softClip(sample, 90.0f);
    } else {
      // Dark: slight attenuation
      sample *= (1.0f + tone * 0.2f);
    }
    return sample;
  }
  
  float applyDCBlocker(float sample) {
    // High-pass filter to remove DC offset
    float output = sample - dcBlockerState;
    dcBlockerState = sample * (1.0f - DC_BLOCKER_COEFF) + dcBlockerState * DC_BLOCKER_COEFF;
    return output;
  }
};

// Global function called from FFT task in audio_reactive
#ifdef USERMOD_AUDIO_EFFECTS_PROCESSOR
void applyAudioEffects(float *vReal, uint16_t samplesFFT) {
  // Use WLED's usermod manager to find and call the AudioEffectsProcessor
  Usermod* um = usermods.lookupName("audio_effects_processor");
  if (um != nullptr) {
    ((AudioEffectsProcessor*)um)->applyEffects(vReal, samplesFFT);
  }
}
#endif
