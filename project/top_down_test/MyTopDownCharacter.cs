using Godot;
using System;

public partial class MyTopDownCharacter : FCharacter {

  private AnimatedSprite2D sprite;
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
    sprite = GetChild<AnimatedSprite2D>();
  }

  public override void _PhysicsProcess(double delta) {
    base._PhysicsProcess(delta);
    animator.CurrentSpeed = movementComponent.GetCurrentSpeed();
    animator.SetBlendSpace2DParameter("idle", GetDirection());
    animator.SetBlendSpace2DParameter("move", GetDirection());
    if (GetDirection() == Vector2.Left) {
      sprite.FlipH = true;
    }
    else if (GetDirection() == Vector2.Right) {
      sprite.FlipH = false;
    }
  }
}
