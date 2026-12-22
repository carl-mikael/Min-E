struct draw_command
{
	uint32_t index_count;
	uint32_t instance_count;
	uint32_t first_index;
	uint32_t base_vertex;
	uint32_t base_instance;
};

struct draw_info
{
	uint32_t index_count;
	uint32_t first_index;
	uint32_t base_vertex;
};

Static object
- Transform
- Mesh

Instance object
- Transform
- Which mesh

Need to upload draw_command[]

Instead of uploading instance_offset as an attribute,  upload all model matrices for a specific mesh next to each other,  and pull them using gl_BaseInstance + gl_InstanceID.

Each instance would have its own aabb as well, which could be pulled and stored in the same way.

How would instance model matrices be uploaded and pulled using GPU driven rendering?
- I think I would store all model matrices in a storage.
- And recalculate a sparse set every frame based on how many and which models weren't culled.
Maybe each aabb has which mesh it's connected to, and which instance it is.
And based on atomic current instance count as index, stores an index to the instance's model matrix in the model matrices array.

Seems like that's kind of how to do it, found this:
https://vkguide.dev/docs/gpudriven/compute_culling/

Each instance would have its own idx.
Each mesh/draw command would have its own idx.

InstanceMesh: Instance idx -> Mesh/Draw command idx
An array, with as many elements as instances in the scene. Each index would store which mesh/draw command it belongs to.

Instance idx -> Model Matrices
An array, with as many elements as instances in the scene. Each index would store its model matrix.

Draw commands
An array, with as many elements as different meshes exist in the scene. Each element would store the draw command to draw the mesh. The instance count would start off as 0, meaning no mesh is drawn by default.

Mesh/Draw command idx -> TextureStorage
Aahh, I was thinking this would be annoying as a model should be able to use multiple textures, but when I wrote it I realized that a model is just multiple meshes, and that each mesh would be using a single texture each.
It would map the mesh's idx to the texture to draw it with.

InstanceAABB: Instance idx -> AABB
Because each instance can scale and rotate, they would all need their own aabb.

DrawMap: Base Instance + current instance count -> Instance Idx
Array with as many elements as instances.
Each element would be an instance to draw.

**Culling compute shader**
For each instance idx.
Pull AABB, check visibility.
aabb = InstanceAABB[InstanceIdx]
if visible(aabb):
- get mesh:
	- Mesh idx = InstanceMeshes[InstanceIdx]
- get draw command:
	- DrawCommand = DrawCommands[MeshIdx]
- Atomic DrawCommand.instances++
- DrawMap[MeshIdx + DrawCommand.instances-1] = InstanceIdx

Feedback from AI:
 - It suggested storing one AABB per mesh and transforming it using the model matrix.
 - It suggested storing one model matrix per model. So each mesh of a model wouldn't duplicate it.
 That makes sense.

ModelMatrices, containing a transform per model
MeshModel: Mesh Idx -> ModelMatrices
It would contain as many elements as unique meshes, and each element would point at the transform the mesh should use.

So for an instance mesh to get its transform:
MeshIdx = InstanceMesh[InstanceIdx]
ModelIdx = MeshModel[MeshIdx]
Transform = ModelMatrices[ModelIdx]

and to pull aabb it would instead be:
meshAABB = meshAABB[meshIdx]
instanceAABB = Transform * meshAABB

Asked for feedback again, and aaagh, I forgot that this removed instancing.

A model could be mesh 0->3
MeshIdx = InstanceMesh[InstanceIdx]
TransformIdx = InstanceModelMatrix[InstanceIdx]
And as AI suggested in the feedback, this could become:

struct Instance
{
	uint32_t meshIdx;
	uint32_t transformIdx;
};

Instance = Instances[InstanceIdx]
Transform = ModelMatrices[Instance.transformIdx]

Because then Instance Idx 0->3 could be part of the same model, all pointing to the same Transform.

### Structure Cleaned
// **Instances**: Instance idx -> {Mesh Idx, Transform Idx}
**MeshMap**: InstanceIdx -> MeshIdx
**TransformMap**: InstanceIdx -> TransformIdx
**Transforms**: Instance Transform Idx -> Transform
**DrawCommands** (Meshes): MeshIdx -> {index_count, instance_count, first_index, base_vertex, base_instance}
**TextureMap**: InstanceIdx -> TextureIdx
**TextureStorage**: TextureIdx -> Texture
**BoundingBoxes**: MeshIdx -> AABB
**DrawMap**: MeshIdx + current instance count -> Instance Idx
#### Culling Compute Shader
For each instance idx.

// AI almost got the better of me. Instance = Instances[InstanceIdx]
MeshIdx = MeshMap[InstanceIdx]
TransformIdx = TransformMap[InstanceIdx]
aabb = BoundingBoxes[MeshIdx]
Transform = Transforms[TransformIdx]
instanceAABB = get_transformed_aabbb(aabb, Transform)
if visible(instanceAABB):
- get draw command:
	- DrawCommand = DrawCommands[MeshIdx]
- Atomic DrawCommand.instances++
- DrawMap[MeshIdx + DrawCommand.instances-1] = InstanceIdx
#### Vertex Shader
The MeshIdx would represent the element in the DrawCommands array to draw that mesh, meaning it would be equal to DrawID when calling draw with all commands.

let MeshIdx = gl_DrawID
InstanceIdx = DrawMap[MeshIdx + gl_InstanceID]
TransformIdx = TransformMap[InstanceIdx]
Transform = Transforms[TransformIdx]
TextureIdx = TextureMap[InstanceIdx]
#### Fragment Shader
Texture = TextureStorage[TextureIdx]
#### Buffers and CPU thinking
// **Instances** would need as many elements as meshes in the scene.
- The Transforms & Mesh-/Texture-Maps should be created after all models has been loaded. One entry per mesh. Allocated without data.
- I think the TransformMap should be static, built once and stay the same, as it describes the relation between which mesh belongs to which model/transform. Should share the order in which the meshes were loaded.
- BoundingBoxes should be static, built once, during/after models has been loaded, uploaded once after all models have been loaded. Should share the same order as the meshes were loaded.
- DrawCommands should be built once, during/after models has been loaded, uploaded once after all models have been loaded.  Should share order in which meshes were loaded.
- Transforms should be dynamic. It should be created with fixed size after loading all models. Should share the order in which the models were loaded. An index should be updated when a model changes transform.
- TextureStorage should be uploaded once and be static after all textures has been loaded.

- [x] **TextureMap** would need as many elements as meshes in the scene.
- [x] **TransformMap**: would need as many elements as meshes in the scene.
- [x] **MeshMap**: would need as many elements as meshes in the scene.
- [x] **DrawMap** would need as many elements as meshes in the scene.

- [x] **BoundingBoxes** would need as many elements as unique meshes.
- [x] **DrawCommands** would need as many elements as unique meshes.

- [x] **Transforms** would need as many elements as models in the scene.

- [x] **TextureStorage** would need as many elements as unique textures.

Update all (/dirty) MeshMappings
Update all (/dirty) TextureMappings
Update all (/dirty) Transforms

DrawMap.Clear(); // Zero out which instances to draw
DrawCommands.InstanceCount.Clear(); // Default to no visible meshes
CullComputeShader(); // Increase DrawCommands.InstanceCounts

MultiDrawElementsIndirect(DrawCommands)

**I think I accidentally listened to AI without thinking**
I don't think I want the "Instance" struct. Would probably become a cleaner on the CPU to keep it SoA.
It does add more indirections on the GPU though, it's probably fine though. Could be interesting to profile the different approaches if I have time.

**How to map textures?**
I don't think a model should own a specific texture.
So I'll import model and textures separately. And,
in the editor the user will have to assign which mesh should use which texture.
That information should be stored on disk.
