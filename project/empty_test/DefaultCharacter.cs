using Godot;

public partial class DefaultCharacter : FCharacter {
  private void Quit(FEnhancedInput.InputEventType type, float strength) {
    GD.Print($"ui: {type}, {strength}");
    if (type == FEnhancedInput.InputEventType.Completed) {
      GetTree().Quit();
    }
  }

  public override void _SetupInputComponent(FInputComponent ic) {
    base._SetupInputComponent(ic);
    ic.BindAction("ui_accept", Callable.From<FEnhancedInput.InputEventType, float>(Quit));
  }
}
