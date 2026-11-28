I don't want it to be event based, it's annoying to handle scope. Instead, I want it to build input data and store it, based on owner/action. If a player presses W, it would store vec2{0, -1}. If the player presses W and S it should store vec2{0}.

Stuff:
1. The input system should be able to construct a vec2 from 2 pairs.
2. User should be able to bind an action and an inverse.
3. The user should be able to get a value -1 to 1 from an action.


32 unique actions.
key -> action.
