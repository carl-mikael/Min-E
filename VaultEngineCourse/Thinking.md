- Ok task is:
	- to create scene graph, hierarchy of relative transforms,
	- axis aligned bounding boxes based on children bounding boxes,
	- and frustum culling, reducing draw calls to meshes not visible to the camera.

The hierarchy should be defined on the CPU.
I want the CPU to be able to translate transforms, and change the tree structure.
Feels like it would be easier to work with, debugging, and more flexible.

Entities transforms should be relative to parent.
In code, this means that when a parent entity's transform is changed
1. all child entities transforms should reflect the change
2. was thinking it could also mean they would pull the parent's global transform in the vertex shader, but, then all child entities would be dependent on their parent's calculating their global transform first.
Requirement is that object properties are defined relative to parent, and not as absolute values.
Meaning 1. would break that requirement.

When does the engine need the absolute values?
- When it sets the position of a vertex.

Could calculate the absolute transforms just before uploading them to the GPU.
To calculate them I would need the hierarchy.

I could create the initial bounding boxes between loading the assets from disk, and uploading their vertices, and indices to the GPU.

How would I create the hierarchy?
Hardcode it, at first at least.

Thinking about instancing.
It doesn't make sense that instances would be child entities of original parent, as they might have completely different positions.

The hierarchy should probably be persistent over frames, as entities probably don't move around much in the hierarchy.

What would the hierarchy organize?
- Relative Transforms. Don't couple this directly to entity transform. This way you could have empty "objects" which other objects can be relative to. And, I'm not planning on using entities for everything. I.e. the player isn't an entity.
- aabb:s for frustum culling. 

Could it be two different hierarchy's? One for relative transforms, and another for aabb:s?
That would fix the instancing issue of having offsets relative to original, but not having to draw them at the same time.
And, also, it kind of just makes sense as it's different things. Similar to SoA.
But, also, it would be like double the cost. And, it's probably just better to handle instances differently, instead of designing the system around the edge case.
Buuuuut then again, everything with a transform might not need an aabb for frustum culling...
I.e. a sphere collider that isn't drawn, but has a transform relative to some other object.

How would you create an hierarchy of aabb:s? What does each node represent?
I guess it's like a dependency chain. Like a promise that when the parent isn't visible, the children aren't either. So i.e. a node might be a room inside the house, all things in the room would be parented to the room.
How would the dependencies be created or be known?
If one aabb is inside another, then it's a child node.
Hmm, I mean, this is very similar to position/transform.

Every aabb will have a position, so what if they don't have their own hierarchy and is just created from the transform hierarchy?

I would need to store the aabb:s somewhere.
Translate them using a transform.

How would a hierarchy node be connected to an entity/mesh?
What would the hierarchy node store? Relative transform.
How would an entity/mesh be connected to a node?
The thing that needs the transform would hold/get a handle to that node.

To get the absolute transform, the tree would have to be walked from root to target node.
To get the aabb of a node, the tree would have to be walked from leaf to target node.

I really don't like the idea of storing transforms relatively, it just seems like so much pain for no profit.