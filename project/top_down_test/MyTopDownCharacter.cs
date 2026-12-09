using Godot;
using System;

public partial class MyTopDownCharacter : FCharacter {

  private AnimatedSprite2D sprite;
  private FTopDownMovementComponent movementComponent;
  private PlayerAnimator animator;
  private FInputComponent inputComponent;

  private T GetChild<T>() where T : Node {
    foreach (var child in GetChildren()) {
      if (child is T t) {
        return t;
      }
    }

    return null;
  }

  private void QuitLevel() {
    animator.OnAnimationPlayFinished -= QuitLevel;
    GetTree().Quit();
  }

  private void KillPlayer(FEnhancedInput.InputEventType type, float strength) {
    if (type == FEnhancedInput.InputEventType.Completed) {
      inputComponent.DisableInput();
      animator.OnAnimationPlayFinished += QuitLevel;
      animator.PlayAnimation("die", 1.0f, false);
    }
  }

  private void Attack(FEnhancedInput.InputEventType type, float strength) {
    if (type == FEnhancedInput.InputEventType.Started) {
      animator.IsAttacking = true;
    }
  }

  private void OnFrameEvent(StringName name, Variant data) {
    if (name == "start_attack") {
      GD.Print("start attack");
      inputComponent.DisableInput();
    }
    else if (name == "end_attack") {
      GD.Print("end attack");
      inputComponent.EnableInput();
      animator.IsAttacking = false;
    }
  }

  public override void _SetupInputComponent(FInputComponent ic) {
    inputComponent = ic;
    ic.BindAction("debug_die", Callable.From<FEnhancedInput.InputEventType, float>(KillPlayer));
    ic.BindAction("attack", Callable.From<FEnhancedInput.InputEventType, float>(Attack));
  }

  public override void _Ready() {
    movementComponent = GetChild<FTopDownMovementComponent>();
    animator = GetChild<PlayerAnimator>();
    sprite = GetChild<AnimatedSprite2D>();
    animator.OnFrameEvent += OnFrameEvent;
  }

  public override void _PhysicsProcess(double delta) {
    animator.CurrentSpeed = movementComponent.GetCurrentSpeed();
    animator.SetBlendSpace2DParameter("idle", GetDirection());
    animator.SetBlendSpace2DParameter("move", GetDirection());
    animator.SetBlendSpace2DParameter("attack", GetDirection());
    if (GetDirection() == Vector2.Left) {
      sprite.FlipH = true;
    }
    else if (GetDirection() == Vector2.Right) {
      sprite.FlipH = false;
    }
  }
}
