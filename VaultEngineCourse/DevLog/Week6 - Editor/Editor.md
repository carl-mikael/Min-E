What even is an editor?
- Tool to represent game state
- Tool to change game state
- Tool to manage scene.
	- Tool to load scene
	- Tool to save scene

Think of it as a tool to create a scene file.

How is it supposed to know what to show?
How does it get the information?

I see 2 alternatives:
1. The game uses the editor to show stuff. This feels very whack. Every game would need like an editor module that's not included when shipped, or guard everything with EDITOR. This seems horrible.
2. The engine has a common structure that's used no matter which game it's for. The editor could visualize the information in the common structure.

Lets start off by only supporting ECS, even though I don't like the idea of everything to being an ECS entity. I can support other things later if I have time.

ECS will be the (first) common structure the editor supports.

The editor should allow the user to:
- Inspect an entity, see which components it has
- Inspect a component, see what values it has
- Add/remove an entity
- Change an entity's component
- Change a component's value