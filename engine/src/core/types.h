#pragma once

// Right now I'm assuming vertex layout & attributes. Not a big fan of this but
// due to deadlines I'll do it for now.
// Don't want to decide which types the user should use, so I'm keeping it
// generic.
struct vertex
{
	float pos[3];
	float normal[3];
	float uv[2];
};
