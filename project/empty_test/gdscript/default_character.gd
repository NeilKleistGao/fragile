extends FCharacter

func _setup_input_component(ic: FInputComponent) -> void:
  print("GDSCRIPT_EMPTY_TEST: input component ready")
  ic.bind_action(&"ui_accept", _on_accept)


func _on_accept(started: bool, ongoing: bool, completed: bool, strength: float) -> void:
  print("GDSCRIPT_EMPTY_TEST: ui_accept started=%s ongoing=%s completed=%s strength=%s" % [started, ongoing, completed, strength])
  if completed:
    get_tree().quit()
