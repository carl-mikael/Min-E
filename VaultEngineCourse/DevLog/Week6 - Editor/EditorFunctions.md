Current limitations:
- Doesn't handle instance offsets. It only works with 0.
	- Not really handling offsets at all.
	- Sets capacity in core::add_scene
	- Uploads offsets in core::upload_scene
		- This is just dummy data. That matches the number of entities used, so each entity just has the data it needs, so stuff can be drawn.

Editor should have access to:
- [x] A function that takes a scene file path which it can read, and load.
- [x] A function that takes a scene file path which it can write the current entity state to.
- [x] A function to reload a scene from disk

- [x] (Not specific to engine) Update render command after changing engine state
	- [x] Create Scene: Should create all needed buffers

- [x] A function to add an entity to the current entity state
- [x] A function to remove an entity from the current entity state
	- [x] Remove last
	- [x] Remove any

- [x] A function to select an entity (set it as current entity)
- [x] A function to switch which mesh the current entity has
- [x] A function to switch which texture the current entity has