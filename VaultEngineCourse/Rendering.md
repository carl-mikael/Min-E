**Plan**
One render state. It has one VAO/handle.
Load everything on start up.
- Meshes
- Textures

**Renderer State**
- used slots
- vertices
	- slot used
	- handle to storage
	- capacity
	- size
- indices
	- handle to storage
	- capacity
	- size
- instance offsets
	- slot used
	- handle to storage
	- capacity
	- size
- 3D Texture Storage
	- storage handle
	- texture dimensions (width/height)
	- format
	- capacity (tot layers)
	- size (layers used)

And engine would have
- Renderer state
- Array of renderer scenes
- Current renderer scene (an index into the array)

Right now all models has to be uploaded at the same time, which is why I currently won't save the handles to vertices, and indices. Aaagh I'll add it.

Would be nice with a single (indirect) commands storage. But, I can't see how that would work when adding entities are allowed. Maybe in the future for static data. Could also be that I'm overlooking something here.

Would also really want to track how much memory that the engine is allocating on the GPU, but I don't have time for that right now.

**Renderer Scene**: What would I need to render a specific scene using the renderer state?
- [x] Texture map Storage
	- handle
	- capacity (Max as much as renderer state's Tex3D's storage)
	- size
- [x] Model matrices Storage
	- handle
	- capacity
	- size
- [x] Commands Storage
	- handle
	- capacity
	- size
- [x] Instance Offsets Storage
	- handle
	- capacity
	- size

Switching scene would mean:
1. Binding scene's tex map storage
2. Binding scene's model matrices storage
3. Bind scene's instance offsets storage
4. Binding scene's commands