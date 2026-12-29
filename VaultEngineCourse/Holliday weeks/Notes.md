We have no specific deliverables to produce this week.
I feel like my engine is messy and would like to clean it up a bit as well as handling instancing.

Things to fix on top of my head:
- [ ] Instances should not be relative, they should own their own transform
- [ ] Allow models to use more then one texture each

I should probably:
- Not store transforms as mat4 on the CPU, and instead store, pos, scale, rotation.
	- So it's more readable, and won't loose information if the scale becomes 0.

What would instances be? Because they wouldn't use the "mesh component", that the other normal entities use, as it contains the draw command. The instance would instead need to store, or by meta information be deducible, which mesh it's connected to.

I think it's really about time I figure out what I want the engine should be able to do. So I have something to base my decisions from.