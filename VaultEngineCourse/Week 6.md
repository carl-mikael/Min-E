- I now have created, possibly, the worst creation of all time, meant to represent an editor. I might actually fail the "The editor should be at least *slightly* more efficient than editing the scene file itself...". I would like to work more on it so it doesn't suck, still very excited about making a procedural system to generate entities and their values. But, I think I need to work on what I have so far. I.e. my ECS system doesn't really do much, it should probably be able to handle "deletion" for real instead of hiding components... I need to add the player back. Yeah, I've some  stuff to do before I add more new cool shit. faaah.

- prvalue is value that doesn't have memory yet, so you can't access members of it or get its address. It's like an instruction on how to create an object. If a function return T{values} it returns a prvalue. It stands for pure rvalue. I think RVO stands for return value optimization.
- There's also NRVO named return value optimization and I'm not sure about the details but if you're lucky (lol) the named value is part of the callers scope. I want to learn more about this.

- Doing static_cast to remove warning might be a mistake. I lose information where stuff might break;

- I struggle hard thinking about editor and how everything should come together.

- The creator of RenderDoc is my savior.

- Ok added ECS to engine state. Added core namespace and function for game can call to allocate ECS. Another function to add entity. But, storing renderer::draw_command as mesh doesn't really hold up anymore. Because, removing an entity would result in loss of information, I only stored the mesh draw command on the entities. I think I'll add an asset manager state that stores the asset data. And then the mesh component could either copy or redirect to the asset manager's data. I'm not completely sure how to handle instancing yet.

- New idea that I'm even more excited about. VFX artist friend taught me a bit about how Houdini works. It's a program where you create stuff procedurally. He showed me how he used a mesh as input, dragged some nodes (procedures) from it, and then had an effect where the mesh exploded, and could switch which mesh was used. I think that's absolutely sick, and somewhat in line with how my engine works so far.
	- So how would this idea be translated into my engine? It will create entities procedurally. An entity as input and the user provides which procedures to apply to it. I.e. transform.
	
- This week's assignment is to create the/a level editor. Had an idea that I'm pretty stoked about:
	- What if I create a neural network that reads a drawing and outputs which meshes are needed. Maybe unreasonable but would be sick af. Without having done a nn before, I think getting multiple outputs and also the positions would be tricky. Might have to divide the image, but would I not need to know which parts are used to divide it... Ohh wait maybe this is the token thing. If the image is divided into a grid, and each square is a token. The nn can output one output that's a transformed grid, where each cell now represents which model. Having a mesh cross cells would be an issue though, since each output cell has to represent a complete mesh/part.
		- I wonder if the output token could be like half which model and half how to modify it.
		- Would I need to retrain the model for each new model imported though?
		- Also, I would need to train it...
	- What if I instead just parsed the image? It would be very cool. Oooo what if I create it like a domain language. Using tokens like straight line (direction), corner (direction), and white space. Then use the tokens to construct atomic labels like square, and triangle.

- Tried adding back scene switching. It's not working :c. First scene renders like once, freezes, then all textures become black. I can switch to the other scene, all textures are black, and can't switch back. Haven't looked into it yet, but I think I don't handle multiple texture storages. Feels like I'm overwriting data since I can switch once but not back. RenderDoc time.
	- Also, right now, I'm creating one vao per scene. Uploading everything twice to the GPU. Will fix.
- Was binding stuff during creation. That's why textures were black initially.
- This is why textures were black after switching scenes, oops. That's 1024 on width & height, and max layers is 1048. Just about 17gb. Guess I'll have to manage GPU memory and not allocate like there's no next frame. I'll make the user decide how much to allocate.
- I'll start tracking, in code, how much memory is uploaded.
- Still can't switch scene back though.
	- Not exactly sure what I changed that made it work. I was messing up the current_scene* somehow/somewhere, probably the comparison where I was toggling it between first and second &game_scene. Anyhow, scene switching is soo back. Still uploading stuff twice thought, started with that to get stuff working again before doing a more robust solution.
![[Pasted image 20261130232711.png]]

- New input system is sooooooooo much cleaner. One minor bug is that if W is being held and Up is pressed and released, the forward state will be 0 instead of -1. Should probably create an Enum for the combination of Pressed and Released. Brb.
![[Pasted image 20261130195754.png]]

Very nice.
![[Pasted image 20261130200350.png]]

- Handling input in the loop:
![[Pasted image 20261130200511.png]]