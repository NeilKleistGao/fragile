extends FCharacter

func _setup_input_component(ic: FInputComponent) -> void:
  print("GDSCRIPT_EMPTY_TEST: input component ready")
  ic.bind_action(&"ui_accept", _on_accept)


func _on_accept(type: FEnhancedInput.InputEventType, strength: float) -> void:
  print("GDSCRIPT_EMPTY_TEST: ui_accept type=%s strength=%s" % [type, strength])
  if type == FEnhancedInput.InputEventType.INPUT_COMPLETED:
    get_tree().quit()
