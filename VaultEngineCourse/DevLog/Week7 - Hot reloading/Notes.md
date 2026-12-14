models hot reload problems:
- When a model is reloaded it adds a new handle instead of replacing the old one.
	- [x] Replace the old handle instead of adding a new one, when reloading a model.
- Because I'm storing all vertices in contiguous memory, I just reload all models if any model is dirty.
	- [ ] Parse only the dirty model
	- [ ] Copy the untouched data, and insert the new data
		- | data that is fine | dirty data | data that is fine | -> create new buffer with relative size and how the size of the dirty data changed -> copy all data before the dirty data, then add the new data, then copy the data that's fine, that was stored behind to after the new data.

texture hot reload problems:
- The am state's "textures_loaded" increases when reloading a texture.
	- [x] It should not change since we aren't adding a new texture.
- Reloading all textures
	- [x] Reload only dirty texture(s)