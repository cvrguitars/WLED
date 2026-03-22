# Audio Effects Processor Usermod

Provides guitar-friendly audio effects processing for audioreactive lighting. Applies distortion, saturation, reverb, and tone shaping to the audio signal **before FFT analysis**, so lights react to the effected guitar sound rather than the raw pickup signal.

## Features

- **Saturation/Drive**: Pre-distortion gain to simulate amp drive behavior
- **Distortion Types**: 
  - Soft clipping (smooth, tape-like)
  - Hard clipping (punchy limiting)
  - Asymmetric clipping (diode-like, guitar amp character)
- **Reverb**: Simple delay-line reverb with tunable decay and delay time
- **Tone Shaping**: Brightness/darkness control (dark amp tone vs. bright)
- **DC Blocker**: Automatic removal of DC offset introduced by effects

## Usage

### Enable in Build

Add to your `platformio_override.ini` or use the `guitarled_v1` environment (which already includes this):

```
-D USERMOD_AUDIO_EFFECTS_PROCESSOR
```

Also add the include and registration lines to `wled00/usermods_list.cpp`:
- Header: `#include "../usermods/audio_effects_processor/usermod_audio_effects_processor.h"`
- Registration: `usermods.add(new AudioEffectsProcessor());` (inside `registerUsermods()`)

### Configure via cfg.json

After enabling the usermod, you can configure effects via the WLED web UI or directly in `cfg.json`:

```json
{
  "audio_effects_processor": {
    "enabled": true,
    "distortionAmount": 80,      // 0-255: intensity of distortion
    "distortionType": 0,         // 0=soft, 1=hard, 2=asymmetric
    "saturationGain": 60,        // 0-255: pre-gain (amp drive)
    "reverbEnabled": true,       // enable/disable reverb
    "reverbDecay": 180,          // 0-255: feedback factor (decay time)
    "reverbDelay": 100,          // delay in samples (~2ms per 100 @ 48kHz)
    "ampToneShaping": 50         // 0=dark, 127=neutral, 255=bright
  }
}
```

## Effect Descriptions

### Distortion Amount (0–255)
- **0–20**: Minimal, mostly passes through
- **50–120**: Moderate crunch (useful for rock/blues)
- **150–255**: Heavy overdrive/fuzz

### Distortion Type
- **0 (Soft Clip)**: Smooth saturation, like tape or tube saturation (default, most musical)
- **1 (Hard Clip)**: Aggressive limiting, punchy and defined
- **2 (Asymmetric)**: Diode-like clipping, asymmetric response (characteristic amp tone)

### Saturation Gain (0–255)
Pre-drives the distortion curve, simulating how hard you're pushing an amp.
- **0–50**: Clean overdrive character
- **100–180**: Moderate drive
- **200–255**: Maximum saturation/compression

### Reverb Decay (0–255)
Controls how long the reverb "feedback" persists:
- **0–50**: Short, tight reverb (room-like)
- **100–180**: Medium reverb (hall-like)
- **200–255**: Long, washy reverb (spacey)

### Reverb Delay (sample count)
Physical delay time in samples (48,000 samples = 1 second @ 48kHz):
- **20–50**: Very short, fluttery character
- **100–300**: Typical room/hall
- **500+**: Long space/pad effect

### Amp Tone Shaping (0–255)
EQ-like coloring:
- **0–50**: Dark, bass-heavy (like a cranked bass amp)
- **127**: Neutral/flat (no tonal coloring)
- **200–255**: Bright, treble-boosted (like a cutting lead tone)

## How It Works

1. **Audio sampling**: Audioreactive reads guitar signal from ADC/I2S
2. **Effects chain** (this usermod):
   - Saturation (pre-gain + soft clipping)
   - Distortion (tone shaping via clipping)
   - Reverb (delay-line + feedback)
   - Tone coloring
   - DC blocker (cleanup)
3. **FFT analysis**: Audioreactive computes frequency bins on the effected signal
4. **Effects visualization**: Lights react to the shaped audio, matching guitar tone

## Performance Notes

- Very lightweight: ~5–10ms CPU per FFT frame on ESP32-S3
- Reverb buffer is fixed at 2400 samples (~50ms), tuned for guitar effects
- No memory allocation after init, all buffers pre-allocated
- Safe to enable with `WLEDMM_FASTPATH` and audioreactive simultaneously

## Tips for Guitar Use

- **Clean tone matching**: Set `distortionAmount=20`, `saturationGain=40`, `reverbDecay=100` for subtle effect mirroring
- **Crunchy rock**: Use `distortionAmount=120`, `distortionType=0`, `saturationGain=80`, `ampToneShaping=100`
- **Synth-like**: Maximum reverb (`reverbDecay=240`, `reverbDelay=200`) for washy modulation
- **Amp impulse simulation**: Use `ampToneShaping` to shift the perceived "amp color" without true convolution

## Integration with Playlist Controller

This usermod works seamlessly with `USERMOD_PLAYLIST_CONTROLLER` to let you switch presets while effects parameters are applied per-effect or globally.

## Credits

Designed to enhance the `guitarled_v1` build with immersive, guitar-optimized audioreactive visualization.
