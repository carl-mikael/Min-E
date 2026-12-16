Memory efficient, in usage and layout.
Fast.

Using GPU driven rendering.

Able to render models with different textures.
Able to render models that are moving.

Able to create the environment procedurally, and save it, using a tool
- I.e. a node graph.

Able to have a player that
- has movement
- can collide with the environment

Able to play animation using VAT - Vertex Animation Texture
- Move geometry - an animation, bush/tree leaves moving, or a bunch of birds flying
- Rigid body - destroy a wall

Able to play Sounds
- Positional
- Ambiance

Able to have rain.
- Render Falling
- Render Puddles

Able to use Positional lights.
Able to render Shadows.

### What would the engine need to handle to do this?
Environment would need
- Transform
- Model
	- Mesh
	- Textures
	- aabb
- Instancing
	- Which Mesh

- Lights, position & rotation
-  Sounds, position & rotation
- Ambient Sounds
- Instances, transform, and which mesh
- Camera, transform

Vertex animation textures (VATs)
- Import FBX models
- Shader that handles VAT

Rain
- Draw opaque stuff first
- Draw water