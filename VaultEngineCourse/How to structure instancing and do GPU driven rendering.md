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

**Structure Cleaned**
Instances: Instance idx -> {Mesh Idx, Transform Idx}

Transforms: Instance Transform Idx -> Transform

DrawCommands (Meshes): MeshIdx -> {index_count, instance_count, first_index, base_vertex, base_instance}

TextureMap: MeshIdx -> TextureIdx
TextureStorage: TextureIdx -> Texture

BoundingBoxes: MeshIdx -> AABB

DrawMap: Mesh Base Instance + current instance count -> Instance Idx

**How to execute this?**
Asset manager would need to save a Model Handle, for each model, it would be where its meshes begun, and how many it owns. I think it would be a handle to the mesh handles...
- [x] Rename stuff that's already named model but should be mesh to mesh
- [ ] Store an array mapping MeshIdx to TextureIdx
- [ ] Store Model Handles
- [ ] Create AABBs when loading assets
- [ ] Store an array mapping MeshIdx to AABB

**Ok but you stored drawcommands as the mesh component**
Now when a model can be multiple meshes, what should an object store to represent the model it has? A ModelHandle?

And since everything is already uploaded. To swap/update which models/textures stuff uses, it would be enough to just upload the mapping arrays. That's pretty cool.

I'll have everything be instanced to begin with. I.e. if one golem explodes, all golem explodes.