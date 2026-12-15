using Godot;
using System;

public partial class EnemyCharacter : FCharacter {
  
  private AnimatedSprite2D sprite;
  private FTopDownMovementComponent movementComponent;
  private EnemyAnimator animator;
  
  private T GetChild<T>() where T : Node {
    foreach (var child in GetChildren()) {
      if (child is T t) {
        return t;
      }
    }

    return null;
  }
  
  public override void _Ready() {
    movementComponent = GetChild<FTopDownMovementComponent>();
    animator = GetChild<EnemyAnimator>();
    sprite = GetChild<AnimatedSprite2D>();

    var attackRangeBox = GetChild<FCircle>();
    attackRangeBox.OnActorEntered += OnPlayerEntered;
    attackRangeBox.OnActorExited += OnPlayerExited;
  }
  
  public override void _PhysicsProcess(double delta) {
    animator.CurrentSpeed = movementComponent.GetCurrentSpeed();
    animator.SetBlendSpace2DParameter("idle", GetDirection());
    if (GetDirection() == Vector2.Left) {
      sprite.FlipH = true;
    }
    else if (GetDirection() == Vector2.Right) {
      sprite.FlipH = false;
    }
  }

  private void OnPlayerEntered(FActor actor) {
    GD.Print("Detect: " + actor.GetName());
  }

  private void OnPlayerExited(FActor actor) {
    GD.Print("Lose: " + actor.GetName());
  }
}
