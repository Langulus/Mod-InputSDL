///
/// Langulus::Module::InputSDL
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>
/// Part of the Langulus framework, see https://langulus.com
///
/// SPDX-License-Identifier: GPL-3.0-or-later
///
#pragma once
#include "Export.hpp"
#include <Langulus/Event.hpp>

inline auto TranslateMouse(Uint8 button) -> RTTI::TMeta {
   switch (button) {
   case SDL_BUTTON_LEFT:   return MetaTagOf<Keys::LeftMouse>();
   case SDL_BUTTON_MIDDLE: return MetaTagOf<Keys::MiddleMouse>();
   case SDL_BUTTON_RIGHT:  return MetaTagOf<Keys::RightMouse>();
   case SDL_BUTTON_X1:     return MetaTagOf<Keys::Mouse4>();
   case SDL_BUTTON_X2:     return MetaTagOf<Keys::Mouse5>();
   case 6: return MetaTagOf<Keys::Mouse6>();
   case 7: return MetaTagOf<Keys::Mouse7>();
   case 8: return MetaTagOf<Keys::Mouse8>();
   default:
      LglsError("Missing mouse button event");
      return {};
   }
}
