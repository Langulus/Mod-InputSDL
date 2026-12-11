///                                                                           
/// Langulus::Module::InputSDL                                                
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "InputListener.hpp"
#include "InputSDL.hpp"
#include <Langulus/Event.hpp>


/// Listener construction                                                     
///   @param producer the producer                                            
///   @param descriptor instructions for configuring the listener             
InputListener::InputListener(InputGatherer const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_INPUT("Initializing...");
   Couple(descriptor);
   VERBOSE_INPUT("Initialized");
}

/// First stage destruction                                                   
void InputListener::Teardown() {
   mEventHandler = {};
   mPendingEmits.Reset();
   mReadyEmits.Reset();
   mAnticipators.Teardown();
   ProducedFrom<InputGatherer>::Teardown();
   Things::Part::Teardown();
}

/// React on environmental change                                             
void InputListener::Refresh() {

}

/// Create/remove anticipators to/from the listener                           
///   @param verb the creation verb                                           
void InputListener::Create(Verb& verb) {
   mAnticipators.Create(this, verb);
}

void InputListener::CollectEmits() {
   mReadyEmits = std::move(mPendingEmits);
}

/// Handle point/edge reactions before running held actions for this tick.
void InputListener::Update(EventQueue const& globalEvents, EventQueue const& localEvents) {
   const auto visit = [&](auto&& action) {
      for (auto pair : globalEvents)
         action(pair.GetVal());
      for (auto pair : localEvents)
         action(pair.GetVal());
      for (Event const& event : mReadyEmits)
         action(event);
   };

   if (mEventHandler) {
      if (globalEvents)
         mEventHandler(globalEvents);
      if (localEvents)
         mEventHandler(localEvents);
      for (Event const& event : mReadyEmits) {
         EventQueue batch;
         Things::QueueInputEvent(batch, event);
         mEventHandler(batch);
      }
   }

   bool unfocused = false;
   visit([&](Event const& event) {
      if (event.GetEvent() == MetaTagOf<Events::WindowUnfocus>())
         unfocused = true;
      for (auto const& ant : mAnticipators) {
         if (ant.mEventState != EventState::Hold
         and ant.mEventType == event.GetEvent()
         and ant.mEventState == event.GetEventState())
            ant.React(*this, event.GetPayload());
      }
   });

   for (auto& ant : mAnticipators) {
      if (ant.mEventState != EventState::Hold)
         continue;

      Event const* latest = nullptr;
      if (not unfocused) {
         visit([&](Event const& event) {
            const auto state = event.GetEventState();
            if (event.GetEvent() == ant.mEventType and (state.IsBegin() or state.IsEnd())
            and (not latest or event.GetTimestamp() > latest->GetTimestamp()
               or (event.GetTimestamp() == latest->GetTimestamp() and state.IsEnd())))
               latest = &event;
         });
      }
      if (unfocused or (latest and latest->GetEventState().IsEnd())) {
         ant.mActive = false;
         ant.mHeldPayload.Reset();
      }
      else if (latest) {
         ant.mActive = true;
         ant.mHeldPayload = latest->GetPayload();
      }
      if (ant.mActive)
         ant.React(*this, ant.mHeldPayload);
   }
   mReadyEmits.Reset();
}

/// Automatically create anticipators by analyzing owner's abilities,         
/// searching for events associated with these abilities, and binding them as 
/// anticipators                                                              
void InputListener::AutoBind() {
   TODO();
}

/// Anticipator constructor                                                   
///   @param producer the producer of the anticipator                         
///   @param desc descriptor                                                  
Anticipator::Anticipator(InputListener const* producer, Neat const& desc)
   : ProducedFrom {producer, desc} {
   // What event are we anticipating?                                   
   Event event;
   if (desc.ExtractData(event)) {
      mEventType = event.GetEvent();
      mEventState = event.GetEventState();
   }
   else {
      const auto tags = desc.GetData<RTTI::TMeta>();
      LglsAssert(tags and tags->GetCount() == 1,
         "Invalid event for anticipator from: ", desc);
      mEventType = (*tags)[0].As<RTTI::TMeta>();
   }
   desc.ExtractData(mEventState);
   LglsAssert(mEventType and mEventState.mState >= EventState::Point
      and mEventState.mState <= EventState::Hold, "Invalid anticipator event: ", desc);

   // How do we react on trigger?                                       
   LglsAssert(desc.ExtractData(mScript), 
      "Missing script for anticipator from: ", desc);

   mReaction = mScript.Parse(false);
   LglsAssert(mReaction, "Empty anticipator script: ", desc);
}

void Anticipator::React(InputListener& listener, Many const& payload) const {
   const auto reaction = Temporal::BindPast(mReaction, payload);
   Many output;
   bool skip = false;
   LglsAssert(Flow::Execute(reaction, &listener, output, false, skip),
      "Anticipator reaction failed for ", mEventType, ": ", mScript);
}

/// Stringify the anticipator                                                 
Anticipator::operator Text() const {
   return Text::Format(
      "{}(on {} {}: {})", MetaDataOf<Anticipator>(), mEventState, mEventType, mScript
   );
}
