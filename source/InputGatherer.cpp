///                                                                           
/// Langulus::Module::InputSDL                                                
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "InputGatherer.hpp"
#include "InputSDL.hpp"
#include <Langulus/CppAPI/Platform.hpp>


/// Gatherer construction                                                     
///   @param producer the input module                                        
///   @param descriptor instructions for configuring the gatherer             
InputGatherer::InputGatherer(InputSDL const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_INPUT("Initializing...");
   if (SeekPartAux<Things::Window>(descriptor)) {
      // The window's platform module pumps its own focused input.
      mWindowOwned = true;
      Couple(descriptor);
      return;
   }
   // Create an invisible window so that we can capture and track       
   // the global mouse                                                  
   mInputFocus = SDL_CreateWindow(
      "Input Handle", 1, 1,
      SDL_WINDOW_BORDERLESS | SDL_WINDOW_INPUT_FOCUS
   );

   if (not mInputFocus) {
      // We're probably running without a desktop environment           
      Logger::Warning(this,
         "SDL failed to create input window - SDL won't be used for input. "
         "The gatherer can still collect input from other modules, like FTXUI or GLFW. "
         "SDL_Error: ", SDL_GetError()
      );
      Couple(descriptor);
      VERBOSE_INPUT("Initialized");
      return;
   }

   LglsAssert(SDL_SetWindowRelativeMouseMode(mInputFocus, true),
      "SDL failed to set relative mouse mode. SDL_Error: ",
      SDL_GetError()
   );

   Couple(descriptor);
   VERBOSE_INPUT("Initialized");
}

/// Shutdown the module                                                       
InputGatherer::~InputGatherer() {
   if (mInputFocus)
      SDL_DestroyWindow(mInputFocus);
}

/// First stage destruction                                                   
void InputGatherer::Teardown() {
   mListeners.Teardown();
   ProducedFrom<InputSDL>::Teardown();
   Things::Part::Teardown();
}

/// Produce GUI elements in the system                                        
///   @param verb creation verb to satisfy                                    
void InputGatherer::Create(Verb& verb) {
   mListeners.Create(this, verb);
}

/// Interact with all listeners                                               
///   @param verb interaction verb                                            
void InputGatherer::Interact(Verb& verb) {
   auto gather = [&](Event const& event) {
      for (auto& listener : mListeners)
         listener.OnWindowEvent(event);
      PushEvent(event);
      verb.Done();
   };
   verb.ForEachDeep([&](Event const& event) { gather(event); });
   verb.ForEachDeep([&](Tag const& tag) {
      gather(Event {tag});
   });
}

/// System update routine                                                     
///   @param deltaTime time between updates                                   
///   @param globalEvents global list of events                               
///   @return false if the system has been terminated by user request         
bool InputGatherer::Update(Time deltaTime, EventQueue const& globalEvents) {
   // React to the gathered inputs                                      
   for (auto& listener : mListeners) {
      if (not mWindowOwned)
         listener.Update(deltaTime, globalEvents);
      listener.Update(deltaTime, mEventQueue);
   }

   // Consume the events                                                
   mEventQueue.Clear();
   return true;
}

/// React on environmental change                                             
void InputGatherer::Refresh() {

}
