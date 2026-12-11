///                                                                           
/// Langulus::Module::InputSDL                                                
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/CppAPI/Input.hpp>
#include <Langulus/Scene.hpp>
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

TEST_CASE("Flow emit queues one input per listener in the current subtree") {
   auto root = Thing::Root<false>("InputSDL");
   REQUIRE(root.CreatePart<Things::InputGatherer>());
   auto branch = root.CreateChild("branch");
   auto leaf = branch->CreateChild("leaf");
   auto sibling = root.CreateChild("sibling");

   int parentCount = 0, branchCount = 0, leafCount = 0, siblingCount = 0;
   const auto listen = [](Thing& owner, int& count) -> Things::InputListener& {
      auto created = owner.CreatePart<Things::InputListener>();
      REQUIRE(created);
      auto& listener = created.As<Things::InputListener>();
      listener.SetEventHandler([&count](Things::EventQueue const& batch) {
         const auto event = batch.Find(Things::EventSignature {MetaTagOf<Keys::A>(), EventState::Begin});
         if (event) {
            CHECK(event.GetVal().GetPayload().As<Text>() == "scoped");
            ++count;
         }
      });
      return listener;
   };
   listen(root, parentCount);
   auto& shared = listen(**branch, branchCount);
   listen(**leaf, leafCount);
   listen(**sibling, siblingCount);
   leaf->AddPart(&shared);

   const Flow::Code emit {R"(emit Keys::A(EventState::Begin, Data("scoped")))"};
   auto empty = sibling->CreateChild("empty");
   Things::ExecuteIn(**empty, emit);
   Things::ExecuteIn(**branch, emit);
   Things::ExecuteIn(**branch, emit);
   CHECK(branchCount == 0);
   CHECK(leafCount == 0);
   REQUIRE(root.Update({}));
   CHECK(parentCount == 0);
   CHECK(siblingCount == 0);
   CHECK(branchCount == 2);
   CHECK(leafCount == 2);

   Event typed {Keys::A {EventState::Begin, Text {"scoped"}}};
   auto verb = Verbs::Emit {typed}.In(static_cast<Things::Part*>(&shared));
   REQUIRE(verb.Run());
   REQUIRE(root.Update({}));
   CHECK(parentCount == 0);
   CHECK(siblingCount == 0);
   CHECK(branchCount == 3);
   CHECK(leafCount == 3);
   REQUIRE_THROWS(Things::ExecuteIn(**branch, Flow::Code {"emit (Keys::A, 42)"}));
   REQUIRE(root.Update({}));
   CHECK(branchCount == 3);
}

TEST_CASE("Anticipators run on input updates and defer their own emits") {
   auto root = Thing::Root<false>("InputSDL");
   auto gathererPart = root.CreatePart<Things::InputGatherer>();
   REQUIRE(gathererPart);
   auto& gatherer = gathererPart.As<Things::InputGatherer>();
   auto player = root.CreateChild("player");
   auto listenerPart = player->CreatePart<Things::InputListener>();
   REQUIRE(listenerPart);
   int reactions = 0;
   listenerPart.As<Things::InputListener>().SetEventHandler([&](Things::EventQueue const& batch) {
      if (batch.Find(Things::EventSignature {MetaTagOf<Keys::D>(), EventState::Point}))
         ++reactions;
   });
   Things::ExecuteIn(**player, Flow::Code {R"(
      (.InputListener) create Anticipator(Keys::W, EventState::Hold, {emit Keys::D()})
   )"});
   REQUIRE(root.Update({}));
   CHECK(reactions == 0);

   Things::ExecuteIn(**player, Flow::Code {"emit Keys::W(EventState::Begin)"});
   gatherer.PushEvent(Keys::W {EventState::Begin});
   REQUIRE(root.Update({}));
   CHECK(reactions == 0);
   REQUIRE(root.Update({}));
   CHECK(reactions == 1);
   REQUIRE(root.Update({}));
   CHECK(reactions == 2);

   // A second Begin in the same native batch must outrank the intervening End.
   const auto start = SteadyClock::Now();
   auto begin = Event::From(MetaTagOf<Keys::W>(), EventState::Begin);
   auto end = Event::From(MetaTagOf<Keys::W>(), EventState::End);
   begin.SetTimestamp(start);
   end.SetTimestamp(start + Time {1ms});
   gatherer.PushEvent(begin);
   gatherer.PushEvent(end);
   begin.SetTimestamp(start + Time {2ms});
   gatherer.PushEvent(begin);
   REQUIRE(root.Update({}));
   CHECK(reactions == 3);
   REQUIRE(root.Update({}));
   CHECK(reactions == 4);

   Things::ExecuteIn(**player, Flow::Code {"emit Keys::W(EventState::End)"});
   REQUIRE(root.Update({}));
   CHECK(reactions == 5);
   REQUIRE(root.Update({}));
   CHECK(reactions == 5);

   const auto emitEvent = [&](Event const& event) {
      auto verb = Verbs::Emit {event}.In(&**player);
      REQUIRE(verb.Run());
   };
   end.SetTimestamp(start + Time {3ms});
   gatherer.PushEvent(end);
   emitEvent(begin);
   REQUIRE(root.Update({}));
   CHECK(reactions == 5);

   begin.SetTimestamp(start + Time {4ms});
   gatherer.PushEvent(end);
   emitEvent(begin);
   REQUIRE(root.Update({}));
   CHECK(reactions == 5);

   end.SetTimestamp(begin.GetTimestamp());
   gatherer.PushEvent(end);
   emitEvent(begin);
   REQUIRE(root.Update({}));
   CHECK(reactions == 6);
   REQUIRE(root.Update({}));
   CHECK(reactions == 6);

   gatherer.PushEvent(begin);
   REQUIRE(root.Update({}));
   gatherer.PushEvent(Events::WindowUnfocus {});
   REQUIRE(root.Update({}));
   CHECK(reactions == 7);
   REQUIRE(root.Update({}));
   CHECK(reactions == 7);
}

