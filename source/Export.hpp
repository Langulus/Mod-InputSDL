///                                                                           
/// Langulus::Module::InputSDL                                                
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include <Langulus/CppAPI/Input.hpp>

using namespace Langulus;
using Things::EventSignature;
using Things::EventQueue;

struct InputSDL;
struct InputGatherer;
struct InputListener;

#if 1
   #define VERBOSE_INPUT_ENABLED() 1
   #define VERBOSE_INPUT(...)      Logger::Input(this, __VA_ARGS__)
   #define VERBOSE_INPUT_TAB(...)  const auto tab = Logger::InputTab(this, __VA_ARGS__)
#else
   #define VERBOSE_INPUT_ENABLED() 0
   #define VERBOSE_INPUT(...)      LANGULUS(NOOP)
   #define VERBOSE_INPUT_TAB(...)  LANGULUS(NOOP)
#endif

/// Include SDL                                                               
#include <SDL3/SDL.h>

inline bool IsUnhandledInputNotification(Uint32 type) noexcept {
   switch (type) {
   case SDL_EVENT_CLIPBOARD_UPDATE:
   case SDL_EVENT_JOYSTICK_AXIS_MOTION:
   case SDL_EVENT_JOYSTICK_BALL_MOTION:
   case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
   case SDL_EVENT_JOYSTICK_BUTTON_UP:
   case SDL_EVENT_JOYSTICK_HAT_MOTION:
      return true;
   default:
      return false;
   }
}
