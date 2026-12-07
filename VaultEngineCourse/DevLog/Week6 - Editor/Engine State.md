Has:
- am::state_ (\*am_state)
- renderer::state_ (rend_state)
- core::scenes_ (scenes_state)

core::scenes_ has:
- current scene (an index)
- scenes_array_ scenes

scenes_array_ has:
- entities
- renderer::scene_ rend_data
- handle (to am::scenes)

am_state has:
- model_handles
- scenes_data_ scenes