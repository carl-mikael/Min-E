I don't want it to be event based, it's annoying to handle scope. Instead, I want it to build input data and store it, based on owner/action. If a player presses W, it would store vec2{0, -1}. If the player presses W and S it should store vec2{0}.

Stuff:
1. The input system should be able to construct a vec2 from 2 pairs.
2. User should be able to bind an action and an inverse.
3. The user should be able to get a value -1 to 1 from an action.


Key -> Binding -> State.

'D'/'right'(arrow) could both be connected to 1 Binding, as 'walk right' (user Enum).
 
That binding would have binding  'walk left' as its inverse binding.

The result of 'walk right' is dependent on the state of 'walk left'. How would it get the state?
Store each State with a positive and negative binding?

What kinds of input?
W should produce +1 while pressed, and revert to 0 on release.

If ESC is pressed, it should be marked as changed, and on release, nothing should happen. We wouldn't want the behavior of having menus visible only while holding ESC.

I like the idea of an action queue.

How would the user want to handle input?

// User defined
enum action
{
	YAxis,
	XAxis,
	Pause,
}

vec2 move_input1;

 list[action_data] dirty action data =  input::get_actions(player1);
 for (action_data in dirt action data)
 {
	 switch (action_data.action)
	 {
		 case  action::YAxis
		 {
			 move_input1.y = action_data.value;
		 }
		 case action::XAxis
		 {
			 move_input1.x = action_data.value;
		 }
		 case action::Pause
		 {
			 pause();
		 }
	 }
 }

if (input::is_dirty(action::YAxis || action::XAxis))
{
	vec2 movement = normalize(move_input1) * player_speed * delta_time;
	move(player1, movement);
}

I thiiink that's fine.