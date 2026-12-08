///                                                                           
/// Langulus::Module::InputSDL                                                
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/CppAPI/Input.hpp>
#include <Langulus/Testing.hpp>
#include <Langulus/Allocator.hpp>
#include "../source/InputTranslations.hpp"

using namespace Langulus;
using Things::Thing;

TEST_CASE("SDL mouse button translation") {
   REQUIRE(TranslateMouse(SDL_BUTTON_LEFT) == MetaTagOf<Keys::LeftMouse>());
   REQUIRE(TranslateMouse(SDL_BUTTON_MIDDLE) == MetaTagOf<Keys::MiddleMouse>());
   REQUIRE(TranslateMouse(SDL_BUTTON_RIGHT) == MetaTagOf<Keys::RightMouse>());
   REQUIRE(TranslateMouse(SDL_BUTTON_X1) == MetaTagOf<Keys::Mouse4>());
   REQUIRE(TranslateMouse(SDL_BUTTON_X2) == MetaTagOf<Keys::Mouse5>());
}

TEST_CASE("Unsupported SDL notifications do not interrupt input") {
   REQUIRE(IsUnhandledInputNotification(SDL_EVENT_CLIPBOARD_UPDATE));
   REQUIRE(IsUnhandledInputNotification(SDL_EVENT_JOYSTICK_AXIS_MOTION));
   REQUIRE(IsUnhandledInputNotification(SDL_EVENT_JOYSTICK_BUTTON_DOWN));
   REQUIRE_FALSE(IsUnhandledInputNotification(SDL_EVENT_KEY_DOWN));
   REQUIRE_FALSE(IsUnhandledInputNotification(SDL_EVENT_QUIT));
}

SCENARIO("Input handler creation") {
   static MemoryState memoryState;
   
   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         // Create root entity                                          
         auto root = Thing::Root<false>("InputSDL");

         WHEN("The input gatherer is created via abstractions") {
            auto gatherer = root.CreatePart<Things::InputGatherer>();
            auto listener = root.CreatePart<Things::InputListener>();

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(gatherer.GetCount() == 1);
            REQUIRE(gatherer.CastsTo<Things::InputGatherer>(1));
            REQUIRE(gatherer.IsSparse());

            REQUIRE(listener.GetCount() == 1);
            REQUIRE(listener.CastsTo<Things::InputListener>(1));
            REQUIRE(listener.IsSparse());

            REQUIRE(root.GetParts().GetCount() == 2);
         }

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("The input gatherer is created via tokens") {
            auto gatherer = root.CreatePartToken("InputGatherer");
            auto listener = root.CreatePartToken("InputListener");

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(gatherer.GetCount() == 1);
            REQUIRE(gatherer.CastsTo<Things::InputGatherer>(1));
            REQUIRE(gatherer.IsSparse());

            REQUIRE(listener.GetCount() == 1);
            REQUIRE(listener.CastsTo<Things::InputListener>(1));
            REQUIRE(listener.IsSparse());

            REQUIRE(root.GetParts().GetCount() == 2);
         }
      #endif

      }
      REQUIRE(memoryState.Assert());
      REQUIRE_FALSE(Allocator::CollectGarbage());
   }
}

TEST_CASE("Input listeners deliver queued events to native handlers") {
   static MemoryState memoryState;
   {
      size_t deliveries = 0;
      auto root = Thing::Root<false>("InputSDL");
      REQUIRE(root.CreatePart<Things::InputGatherer>());
      auto* gatherer = dynamic_cast<Things::InputGatherer*>(
         root.GetPartMeta(MetaDataOf<Things::InputGatherer>()));
      REQUIRE(gatherer);

      auto listener = root.CreatePart<Things::InputListener>();
      REQUIRE(listener);
      listener.As<Things::InputListener>().SetEventHandler([&](Things::EventQueue const& events) {
         const auto drop = events.Find(Things::EventSignature {MetaTagOf<Events::WindowFileDrop>(), EventState::Point});
         if (drop) {
            REQUIRE(drop.GetVal().GetPayload().As<Text>() == "dropped-file.txt");
            ++deliveries;
         }
      });
      REQUIRE(root.Update({}));
      REQUIRE(deliveries == 0);

      gatherer->PushEvent(Events::WindowFileDrop {EventState::Point, Text {"dropped-file.txt"}});
      REQUIRE(root.Update({}));
      REQUIRE(deliveries == 1);
      REQUIRE(root.Update({}));
      REQUIRE(deliveries == 1);
   }
   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
}

