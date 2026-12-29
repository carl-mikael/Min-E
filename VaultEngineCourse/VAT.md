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