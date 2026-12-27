using Godot;

public partial class EnemyCharacter : FCharacter {
  
  private AnimatedSprite2D sprite;
  private FTopDownMovementComponent movementComponent;
  private EnemyAnimator animator;
  private FaiController aiController;
  private int hp = 2;
  private bool isDead = false;
  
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
    aiController = GetAiController();

    var attackRangeBox = GetChild<FCircle>();
    attackRangeBox.OnActorEntered += OnPlayerEntered;
    attackRangeBox.OnActorExited += OnPlayerExited;
  }
  
  public override void _PhysicsProcess(double delta) {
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

  private void OnPlayerEntered(FActor actor) {
    if (isDead) {
      return;
    }

    aiController.MoveToActor(actor);
  }

  private void OnPlayerExited(FActor actor) {
    if (isDead) {
      return;
    }
    
    aiController.ClearMoveTarget();
  }

  public void Damage(int delta) {
    hp -= delta;
    if (hp <= 0 && !isDead) {
      isDead = true;
      aiController.StopBrain();
      movementComponent.GetAabb().SetCollisionMode(FCollider.CollisionModeEnum.NoCollision);
      animator.OnAnimationPlayFinished += OnEnemyDie;
      animator.PlayAnimation("die", 1.0f, false);
    }
  }

  private void OnEnemyDie() {
    animator.OnAnimationPlayFinished -= OnEnemyDie;
    QueueFree();
  }
}
