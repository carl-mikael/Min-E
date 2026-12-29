---

kanban-plugin: board

---

## Backlog

- [ ] Use 2 back frame buffers to avoid capping tick rate to monitor hz and still allow for vsync
- [ ] Super set of GLSL, custom pre parsing before uploading source.
	Or
	Slang as shader language. For shader lang features and reflection. https://shader-slang.org/
- [ ] Support vat (vertex animation texture)
- [ ] vertex pulling
- [ ] clang tidy
- [ ] Window resizing
- [ ] Engine Overview
- [ ] add second player back
- [ ] GPU Memory
	- [ ] Let user decide how much to allocate, instead of max.
	- [ ] Track how much is allocated
- [ ] [[Editor]]
- [ ] Should prob handle removing comps/marking them dirty, in ECS... And if you mark them as dirty you should prob be able to reuse them... aaand you should handle walking entities, so the editor doesn't select dirty ones
- [ ] ability to create hierarchy
	- [ ] From a world root object
	- [ ] create child objects
- [ ] make entity transform relative to parent
- [ ] Parents AABBs should be created based on its children's AABBs
- [ ] Frustum culling
- [ ] func(AABBs) -> AABB
	- [ ] test
- [ ] func(vertices) -> AABB
	- [ ] test


## Next



## Now

- [ ] Functionality to force a mesh to be invisible


## Done



***

## Archive

- [ ] Ability to start recording player input
- [ ] Dirty flag pattern should be used to solve shader dependencies caused by hot reloading.
	- What does this mean?
- [ ] Implement code hot reloading of at least one function
- [ ] Ability to save the current state of the program, then return to it at (roughly) any point
- [ ] Ability to replay recorded input
- [ ] Obj files hot reloading
	- [ ] Without reloading them all
- [ ] shader hot reloading draft
- [ ] obj files hot reloading draft
- [ ] texture hot reloading draft
- [ ] Hot reloading should be triggered automatically
- [ ] textures hot reloading
- [ ] Reloading a shader that turns out to be invalid (in the linking stage), a reasonable error message should occur once, after which the dirt flag is cleared
- [ ] The editor should be at least slightly more efficient than editing the scene file itself
- [ ] Multiple scenes, same vao.
	Right now creating a new scene is a new vao, reuploading everything twice.
- [ ] Project structure
	- [x] Engine
	- [x] Folders
	- [x] Game
- [ ] Editor should be capable of:
	- [x] Spawning objects
	- [x] Selecting objects
	- [x] Deleting objects
	- [x] Swapping mesh of selected object
	- [x] Swapping texture of selected object
	- [x] Save the scene to disk
	- [x] Reloading the scene from disk
- [ ] Mouse
	- [x] Toggle visibility
	- [ ] Toggle camera control
- [ ] Iterator for ECS components
- [ ] [[New Input]]
- [ ] [[input system]]
- [ ] Action queue instead of if-statements in engine loop
- [ ] add second scene back
- [ ] add dear imgui to project
- [ ] [[ECS]]
- [ ] At least these Components:
	- [x] Iterate over Name/Tag and log result
	- [x] Use pos for model matrix or offset
	- [x] Store draw info in mesh comp
	- [x] Update at least one entity's draw info, impacting rendering
	- [x] Store texture id on texture comp
	- [x] Player
- [ ] Mem arena
- [ ] Handle Multiple Textures
	- [x] Store multiple textures
	- [x] Pull and use from frag
- [ ] Add mouse rotation control
	- [x] Hide cursor
- [ ] Camera control
	- [x] yaw
- [ ] The players should be able to see each other
- [ ] Flying camera
	- [x] Second player
- [ ] Input System
	- [x] Support multiple players
- [ ] camera1/2 are not model matrices for cameras, but their inverse, bad names.
- [ ] Understand the camera math
- [ ] scene isn't displayed correctly
	If instance isn't first in scene file it's not rendered?
- [ ] Scenes in runtime
	- [x] Switch scene
	- [x] Teleport the players back to start
- [ ] Use scene
	- [x] render objects
	- [x] spawn camera at start pos
- [ ] Scene
	- [x] Custom file format
	Should include:
	- [x] Scene name
	- [x] A start pos
	- [x] A goal pos
	- [x] Object positions
- [ ] Split screen
	- [x] Toggle on/off during runtime
- [ ] Delta time
- [ ] add compilation flags to get warnings
- [ ] Do basic validation. Don't let I/O crash app
- [ ] Allow toggling between obj loaders
- [ ] The obj loader shouldn't have to load the same file twice
- [ ] render_obj(string name, vec3 pos)
	Should not trigger unneeded data transfers to the GPU
- [ ] normals in at least one shader
- [ ] support textures in at least one shader
- [ ] crude directional light
	- [x] test normals
- [ ] f lines should support quads too
- [ ] Impl my own obj loader.
	Handle at least these lines:
	- [x] \#
	- [x] o
	- [x] v
	- [x] vt
	- [x] vn
	- [x] f
- [ ] Add model matrix per model
- [ ] Scene populated with at least 5 imported objects
- [ ] Integrate assimp
- [ ] Learn RenderDoc
- [ ] Go over the code line by line
- [ ] Ensure you can explain the webgl cubes: https://webglfundamentals.org/webgl/lessons/resources/webgl-state-diagram.html?exampleId=triangle#no-help
- [ ] Ensure you understand all the matrices
- [ ] Try indirect multidraw
- [ ] Instance a struct with alignas and upload directly, the first time, instead of using sub-data. For the ubo
- [ ] Try instancing
- [ ] Don't use geom shader for duplication
- [ ] Change between perspective and orthographic view on space
- [ ] Render 2 spheres, 2 pyramids, and 2 cubes
- [ ] Possible to duplicate the shapes with an offset using a geometry shader?
- [ ] Size pyramid over time/frames
- [ ] Render pyramid
- [ ] Move sphere around over time/frames
- [ ] Impl matrices and use uniform buffer for perspective & view: https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL
- [ ] Watch linear transforms and matrices: https://www.youtube.com/watch?v=kYB8IZa5AuE&list=PLZHQObOWTQDPD3MizzM2xVFitgF8hE_ab&index=4
- [ ] Watch matrix multiplication as composition: https://youtu.be/XkY2DOUCWMU?si=MHkV9EOWBNw5a-mF
- [ ] Spin cube over time/frames
- [ ] Render sphere
- [ ] Is there a better way of creating the uniform buffer? Right now it's using GL_DYNAMIC_STORAGE_BIT
- [ ] Ensure you can explain the n0-help example
- [ ] glGetError: https://learnopengl.com/In-Practice/Debugging
	Use Debug Output instead
- [ ] Render House
- [ ] draw_triangle
- [ ] draw_rectangle
- [ ] Add teachers to git repo
- [ ] debug function that only executes in debug mode, and prints the function it's in
- [ ] Update command buffer dynamically.
	Use 2 buffers to ping-pong between. So all the work stays on the GPU.
	Update draw count based on it.
- [ ] Understand the offsets/padding for std140: https://learnopengl.com/Advanced-OpenGL/Advanced-GLSL
- [ ] Call rend::create_world

%% kanban:settings
```
{"kanban-plugin":"board","list-collapse":[false,false,false,false]}
```
%%