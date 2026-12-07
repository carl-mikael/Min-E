Render state will have:

One VAO (the handle) that has:
- Slots
	- Vertices
	- Instance offsets
- 3D Texture storage
	- format
	- layers
	- width, height
	- handle
- texture_map_ubo: which textures entities should use
- camera_ubo
	- Perspective matrix
	- View matrix
- matrices_ubo: entities model matrices
- commands_storage: gpu storage containing indirect draw_commands

Todo.
Add offset and count to commands_storage for scenes. So all scenes can store their commands in commands_storage. And for the draw command that scene command handle containing the offset and count will be used.