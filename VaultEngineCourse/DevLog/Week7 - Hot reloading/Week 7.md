- I learned that it's possible to cast function pointers. It makes sense, just hadn't realized it.

- Learned that a dll is a dynamically linked library. And that we can load it in runtime, get function pointers, and that way have hot reloading in cpp. That functions has to be marked \_\_declscpec(dllexport) to be exported, and to query it by name place it in extern "C", so the name isn't changed. 

- Capacity is a bad name, as it doesn't describe the measurement used, like bytes, or count. Same with size. Used them as I've seen them in others code like std::vector.

- I wonder what's most efficient when it comes to memory access, storing stuff on engine state as pointers or as data. If it's pointers, then the "access" to each data (like renderer_state, am_state, etc.) would be next to each other. If it's data maybe you want to access am_state, but renderer_state is stored first, and it reads memory about that instead. I'm very lost here and it might not even make sense, I know too little about memory and how its layout effects performance. I.e. maybe it doesn't matter because the state is always in cache, which I don't know if it is, I think it would be, but can't say for a certainty. I need to look up which memory gets replaced, like if it's the oldest read into cache, or the oldest read in cache.
	- No matter what it stores, I think it should only store things that will be frequently used (as in, probably wanted during update/tick). To take up as little cache as possible. Both to keep the data compact and to keep space free for other things.
		- I.e. it's probably dumb to store asset names as char[] like I'm doing now, because it's not something I plan on being access every frame. It would probably be better to store a pointer to some other mem, like heap. So it's loaded only when needed, instead of always taking up cache space when it's potentially only used once for uploading at the start of the program.

- If the engine should be able to save a state which it can return to, then I see these options for game state:
	- The game owns its state's memory.
		- 1.
			- Could be a class where it has to define the copy constructor
			- The engine could own the saved state, like a pointer to heap mem
				- And when going back to that state, replace the game state pointer on engine_state.
		- 2.
			- The game state could be pod
			- Engine would store a pointer to it
			- Engine could store a saved state on heap
			- Engine could replace the pointer stored engine_state when it wants to switch to the saved state
	- The engine could own the game state's memory.
		- The game would have to allocate up front.
		- The game state would have to be pod. So it can be trivially copied (I think this is what it's called when it's just pod and no pointer to heap mem, it doesn't require additional procedures for the copy to make sense).
		- 

- Learned about the ',' operator. I didn't know about it before. My understanding of it is that it evaluates everything on the left side, and throws it away and then the right side, and keeps that for the value of the expression. It can come in handy when C++ only accepts one expression, but you want to do multiple things. I.e. in a for loop, instead of only doing ++i, you could do ++a, ++b. 
