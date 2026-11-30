using Godot;
using System;

public partial class MyTopDownCharacter : FCharacter {

  private FTopDownMovementComponent movementComponent;
  private PlayerAnimator animator;

  private T GetChild<T>() where T : Node {
    foreach (var child in GetChildren()) {
      if (child is T t) {
        return t;
      }
    }

    return null;
  }

  public override void _Ready() {
    base._Ready();

    movementComponent = GetChild<FTopDownMovementComponent>();
    animator = GetChild<PlayerAnimator>();
  }

  public override void _PhysicsProcess(double delta) {
    base._PhysicsProcess(delta);
    animator.CurrentSpeed = movementComponent.GetCurrentSpeed();
  }
}
