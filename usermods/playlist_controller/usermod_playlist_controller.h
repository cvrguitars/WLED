#pragma once

#include "wled.h"

// Provide a minimal PlaylistEntry definition (matches fields used below).
// If an upstream definition exists, remove this or guard with an #ifdef.
#ifndef PLAYLIST_ENTRY_DEFINED
#define PLAYLIST_ENTRY_DEFINED
typedef struct PlaylistEntry {
  uint8_t preset; //ID of the preset to apply
  uint16_t dur;   //Duration of the entry (in tenths of seconds)
  uint16_t tr;    //Duration of the transition TO this entry (in tenths of seconds)
} PlaylistEntry;
#endif

// External declarations for playlist globals
extern uint16_t playlistIndex;
extern uint16_t playlistLen;
extern uint32_t playlistEntryDur;
extern uint16_t transitionDelayTemp;
extern bool jsonTransitionOnce;
extern PlaylistEntry *playlistEntries;

// Default pins (override via build flags or cfg.json)
#ifndef PLAYLIST_BTN_FORWARD_PIN
#define PLAYLIST_BTN_FORWARD_PIN -1
#endif

#ifndef PLAYLIST_BTN_BACK_PIN
#define PLAYLIST_BTN_BACK_PIN -1
#endif

class PlaylistControllerUsermod : public Usermod {
public:
  PlaylistControllerUsermod() : Usermod("playlist_controller", true) {}

  void setup() {
    if (!enabled) return;

    // load pin config (readFromConfig is called before setup)
    if (forwardPin >= 0) {
      if (pinManager.allocatePin(forwardPin, false, PinOwner::UM_Unspecified)) {
        pinMode(forwardPin, activeLow ? INPUT_PULLUP : INPUT);
      }
    }
    if (backPin >= 0) {
      if (pinManager.allocatePin(backPin, false, PinOwner::UM_Unspecified)) {
        pinMode(backPin, activeLow ? INPUT_PULLUP : INPUT);
      }
    }
    initDone = true;
  }

  void loop() {
    if (!enabled || !initDone) return;

    unsigned long now = millis();

    // forward button
    if (forwardPin >= 0) {
      int r = digitalRead(forwardPin);
      bool pressed = activeLow ? (r == LOW) : (r == HIGH);
      if (pressed != lastForwardState) {
        lastForwardState = pressed;
        lastForwardChange = now;
      } else if (pressed && (now - lastForwardChange) > debounceMs && !forwardHandled) {
        forwardHandled = true;
        onButtonPressed(1);
      } else if (!pressed) {
        forwardHandled = false;
      }
    }

    // back button
    if (backPin >= 0) {
      int r = digitalRead(backPin);
      bool pressed = activeLow ? (r == LOW) : (r == HIGH);
      if (pressed != lastBackState) {
        lastBackState = pressed;
        lastBackChange = now;
      } else if (pressed && (now - lastBackChange) > debounceMs && !backHandled) {
        backHandled = true;
        onButtonPressed(-1);
      } else if (!pressed) {
        backHandled = false;
      }
    }
  }

  void addToJsonInfo(JsonObject &root) {
    JsonObject user = root["u"];
    if (user.isNull()) user = root.createNestedObject("u");
    if (!enabled) return;
    JsonArray arr = user.createNestedArray("PlaylistController");
    arr.add(String("forward:") + String(forwardPin));
    arr.add(String("back:") + String(backPin));
  }

  void readFromJsonState(JsonObject &root) {
    // no-op
  }

  bool readFromConfig(JsonObject &root) {
    bool configComplete = Usermod::readFromConfig(root);
    JsonObject top = root[FPSTR(_name)]; //WLEDMM 

    configComplete &= getJsonValue(top["forwardPin"], forwardPin);
    configComplete &= getJsonValue(top["backPin"], backPin);
    configComplete &= getJsonValue(top["activeLow"], activeLow);
    configComplete &= getJsonValue(top["debounceMs"], debounceMs);
    return configComplete;
  }

  void addToConfig(JsonObject &root) {
    Usermod::addToConfig(root);
    JsonObject top = root[FPSTR(_name)]; //WLEDMM

    top["forwardPin"] = forwardPin;
    top["backPin"] = backPin;
    top["activeLow"] = activeLow;
    top["debounceMs"] = debounceMs;
  }

  uint16_t getId() { return USERMOD_ID_UNSPECIFIED; }

private:
  bool initDone = false;
  // configuration
  int8_t forwardPin = PLAYLIST_BTN_FORWARD_PIN;
  int8_t backPin = PLAYLIST_BTN_BACK_PIN;
  bool activeLow = true; // momentary buttons usually pull to GND
  unsigned long debounceMs = 50;

  // runtime debounce state
  bool lastForwardState = false;
  bool forwardHandled = false;
  unsigned long lastForwardChange = 0;

  bool lastBackState = false;
  bool backHandled = false;
  unsigned long lastBackChange = 0;

  void onButtonPressed(int8_t dir) {
    // dir: 1 = forward, -1 = back
    if (currentPlaylist < 0 || playlistEntries == nullptr || playlistLen == 0) return;

    // suspend automatic advancement so manual control takes precedence
    suspendPlaylist();

    // adjust playlistIndex (wrap)
    if (playlistIndex < 0) playlistIndex = 0;
    int newIndex = (int)playlistIndex + dir;
    if (newIndex < 0) newIndex = (int)playlistLen - 1;
    if (newIndex >= (int)playlistLen) newIndex = 0;
    playlistIndex = newIndex;

    // set transition/duration values like handlePlaylist does
    playlistEntryDur = playlistEntries[playlistIndex].dur;
    transitionDelayTemp = playlistEntries[playlistIndex].tr * 100; // tr is tenths of secs
    jsonTransitionOnce = true;

    // apply preset (CALL_MODE_BUTTON_PRESET so it behaves like a button)
    applyPreset(playlistEntries[playlistIndex].preset, CALL_MODE_BUTTON_PRESET);
  }
};
