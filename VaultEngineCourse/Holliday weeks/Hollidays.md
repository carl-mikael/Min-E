- Made a debug ssbo buffer that I'm writing compute shader values to and looking at in RenderDoc. Was very simple to setup and very helpful.

- Yeah, maybe it wasn't very smart writing code like this:![[Pasted image 20261216140959.png]]

- I just had a random realization that instead of the input manager using a map, I could just have a fixed sized array, and use the owner id as index.

