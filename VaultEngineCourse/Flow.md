-- Main --
- [x] Game creates callback struct.
- [x] Tells engine to go.

-- Engine go --
- [x] Initiates states.
	- [ ] Create rend_state. Doing temp way to test rn
		- [x] You need to create 3D Texture Storage and other things, look at [[Rendering]]
		- [x] Add instance offsets attrib

-- Before update loop --
- [x] Game/Engine has to load models and textures.
- [x] Asset manager stores model_handles, and outputs vertex and index data.
- [x] Game/Engine has to upload models and textures to the GPU.
- [x] Renderer stores handles, capacities, and sizes.

-- Resources are uploaded: Editor load scene --
- [x] Editor loads/adds a scene from a hardcoded scene file path, like "asset/scene/start_up.sid".
A new scene is created:
- [x] Scene data is stored in am::scenes_
- [x] New core::scene_ in core::scenes_'s core::scenes_array_ is created
	- [x] entities are created
	- [x] renderer::scene_ rend_data is created
	- [x] handle to am_scenes_ is set
- [x] Set current scene
	- [x] core::scenes_ current is set to index 0 (since the scene we added is the first scene in the scenes_array)
	- [x] Bind renderer to use current scene

-- Render Update --
- [x] Engine renders current scene

-- At any time: Editor can load/add a new scene --
Same process as the first time except it doesn't set the current scene to the new one.

-- At any time: Editor can switch current scene --
Setting current scene

-- At any time: Editor can change the entities --

-- After changing entities: Editor can update the scene file --
It would need the file path.
It would read the data on the entities.
It would write the new entity data to the file.

Problem render state doesn't know how much to allocate for and game can't upload resources until render state has allocated stuff. I'll just decide some values.

Problem when building without editor the game doesn't load a map...
New plan:
- [x] Game adds/loads scene preloop
- [ ] Editor has function to switch to any scene (loaded or not already)