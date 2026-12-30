I'd like the engine to support vertex animation textures.
Would be cool if they could be recorded in engine as well.

I was asking AI about the process of creating and importing the textures with Houdini and it spoiled this for me. Would have been nice to figure out for myself that I didn't need to use textures, hadn't even thought about that. What I meant in the question in the image below was about why Houdini couldn't export the texture directly, and why I would have to parse some output data to create the texture.
![[Pasted image 20261227133100.png]]

So what would the engine need to play vat animations?
- Run vertex shader at a fixed frame rate, i.e. at 30 or 60 fps, matching the animation's frame rate.
	- Would pass which frame idx that's currently being played
- Would need to be able to upload textures of variable size.
- Use "correct" texture format and interpolation (interpolate vertically, aka the values, not the vertices)

There's probably many different ways of doing VAT. Because, it would have a huge cost if each frame was a new pos for each vertex, I'm thinking it would cost mesh vertices mem * frames. Different ways I can think of:
- Only store vertex data for vertices that actually change
	- Maybe map vertex + frame -> data. So if it doesn't change it could point at the same data. I think that would make it somewhat cheaper at least.
- In combination with bone stuff, and use it for the bones instead of specific vertices
	- This feels too complicated for my engine right now though
	- Or maybe other like compression types
		- I.e. a group of vertices that should change in the same way
			- Then that change could be stored once for all affected vertices to read from instead of it being duplicated for each vertex
		- Could it be done procedurally somehow?
			- If we map vertices to something like Voronoi groups, pass an explosion position, a force, and a time frame, we could run a compute shader on the Voronoi groups (it feels like it should be faster then doing it right in the vertex shader but I'm not sure, maybe it depends/scales with the number of vertices and groups), calculating the  groups offset on that frame, and using that data in the vertex shader to position the vertices. Could also bake it, but won't.

Maybe I don't need/want VAT.  I think I just want some kind of cool animation/vfx tech. I like the idea of procedural animations too.

Saw this YouTube short: https://www.youtube.com/shorts/QeRfiCkl3yU
And also reminds me of the path moving into place in the Remnant games' labyrinth world.

So which animation do I want?
OOOO, I know.
Different stones on the map.
They can be assembled into different objects.
- A portal?
- A wall
- A platform to jump on
- A rock ball
They should be able to go back to separate stones and go into other objects.

Could also consider other "things" than stone, but I'll reason using stone for now.

How would this work?
Are they one or multiple meshes from the beginning?

One
- If they were one mesh, all of them would be rendered if only one's visible.
- How would it work with different scenes?
- How would the different mesh parts be handled on the CPU?

Multiple
- How would they be combined?

Group of meshes.
A sub-group is chosen, by proximity.
Assuming each mesh has the same number of vertices. If it matters.
When the meshes has been selected, replace them with a single mesh, like in place. User shouldn't notice.
Then interpolate each group (as in the initial individual stones), into their new position.

In the combined object would there still be individual parts, or is everything merged?
Merge would be cooler if it's done in a natural looking way, otherwise parts.

Could start by interpolating each vertex. But, I'm guessing I'd need 2 animations for each object for it to look good, first one for moving each individual stone, and a second one for the merge effect.

How would this work with my current rendering?
Like when replacing the individual meshes, how would I make them invisible?
- Allocate the first draw command as a command that doesn't draw anything. And have objects point to that.

1.
Lets start with 2 cube meshes.
Initially positioned anywhere.
Transformed such that they are stacked on top of each other.
2.
Scale them such that they become a rectangular staff.


What would be needed for the interpolation/merge?
- [x] 2 Different meshes.
- [x] Result mesh, with same nr of vertices
Replace meshes with one mesh. How would this work? The vertices would need to be in world space using different model matrices, but be the same mesh. They should use the new object's model matrix. The vertices should go from world space using old model's transform to the new object's world space using its transform. Soo, world space vertex * inverse new model matrix?

The new model would need two sets of data, current or initial, and goal, and time. How does this work?

The goal model would contain the vertices' goal positions, so I guess they would be translated "backwards", from the initial meshes, until the time reaches goal time.

Should probably do it in a compute shader.
Should be able to pass the model vertices buffer to read.
And would have to pass the initial mesh data.

So I guess
1. Start Mesh, Allocate size = goal mesh
2. Copy initial meshes to Start Mesh
3. Interpolate in compute shader based on time
4. Render what?

How would that work?
Draw command for Goal Mesh.
If the vertices that are being changed aren't the ones in the vertices buffer then nothing will happen... Should I store the Goal Mesh in a separate buffer and change the vertices directly in the vertices buffer?

How to copy the initial meshes?
Comp shader that writes to the vertex buffer at the end mesh.
And reads from the vertex buffer at the different initial meshes. 
And reads the initial meshes transforms.

End mesh base vertex.
Initial mesh base vertex  & transforms & transform idx

Lets start by hardcoding base vertex & transform idx. Could pass an array of those later.
If the initial meshes have different amount of vertices, how would I handle that? The compute shader would run one item per vertex. But, then you would have to map each vertex to which mesh it belongs to. Or, run the compute shader once per mesh to merge. Or, run it once with items = mesh max vertex count, and then an array of vertex count per mesh, and loop in the comp shader, and if an item idx is > current vertex count it returns.

For now I'll assume they have the exact same amount of vertices.


uniform uint initial_base_vertex;
uniform uint initial_transform_idx;

uniform uint goal_base_vertex;
uniform uint goal_transform_idx;

I'm sooo confused. I'm trying to debug the merge comp shader. Trying to set all vertices' positions it touches to 100. But, they are not all moved there. In RenderDoc, when looking at the buffer at the comp shader, it is setting the positions to 100. But, when looking at the vertex data when draw, then it's like random, some have pos 100, others are like untouched.

Ideas was barrier, padding, item count.
AAAAHHg it was the padding with std430. I'm laughing in despair that vec3 is packed as 16 bytes. I had to search it up, and seems to be GPU cache line power of 2 thing.