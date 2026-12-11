///                                                                           
/// Langulus::Module::InputSDL                                                
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Export.hpp"
#include <Langulus/Factory.hpp>
#include <Langulus/Producible.hpp>
#include <Langulus/Time.hpp>
#include <Langulus/Verbs/Create.hpp>

struct Anticipator;


///                                                                           
///   Anticipator                                                             
///                                                                           
/// An input pair used to map an event pattern to a script, track time since  
/// last interaction, count interactions, track state, etc. This anticipator  
/// should anticipate more complex patterns in the future, like gestures.     
struct Anticipator : Referenced, ProducedFrom<InputListener> {
   using CTTI_Producer = InputListener;

protected:
   friend struct InputListener;
   
   // Event and state on which anticipator reacts                       
   RTTI::TMeta mEventType;
   EventState mEventState;

   // Marks the anticipator as active in case of Begin/End events       
   bool mActive = false;
   Many mHeldPayload;
   // Script                                                            
   Flow::Code mScript;
   Many mReaction;

   void React(InputListener&, Many const& payload) const;

public:
   Anticipator(InputListener const*, Neat const&);

   explicit operator Text() const;
};

LANGULUS_MORPHISM(Anticipator, Annies::Text);


///                                                                           
///   Input listener                                                          
///                                                                           
/// Reacts on events by executing custom scripts in the context of the owner  
struct InputListener final : Things::InputListener, ProducedFrom<InputGatherer> {
   using CTTI_Abstract = No;
   using CTTI_Producer = InputGatherer;
   using CTTI_Bases    = Things::InputListener;
   using CTTI_Ability  = Verbs::Create;

private:
   // Control factor (zero means no control, 1 means full control)      
   // Acts as mass modifier for executed scripts                        
   [[maybe_unused]] Real mControlFactor = 1;
   // Anticipators that react on events                                 
   TFactoryUnique<Anticipator> mAnticipators;
   TMany<Event> mReadyEmits;

   void AutoBind();

public:
   InputListener(InputGatherer const*, Neat const&);

   void Create(Verb&);
   void CollectEmits();
   void Update(EventQueue const& globalEvents, EventQueue const& localEvents);
   void Refresh();
   void Teardown();
};

