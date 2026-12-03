#pragma once
#include <Langulus/Text.hpp>

namespace Langulus {
   /// Optional pull interface on InputSDL listeners. Commands retain input order;
   /// payload is the emitting window's event data (empty for keyboard presses).
   struct WindowCommands {
      virtual bool NextCommand(Text& name, Many& payload) = 0;
   protected:
      ~WindowCommands() = default;
   };
}
