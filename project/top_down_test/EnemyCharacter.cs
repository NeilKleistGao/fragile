using Godot;

public partial class EnemyCharacter : FCharacter {
  
  private AnimatedSprite2D sprite;
  private FTopDownMovementComponent movementComponent;
  private EnemyAnimator animator;
  private FaiController aiController;
  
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

    var aabb = movementComponent.GetAabb();
    aabb.ActorCollisionBegun += Attack;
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
    aiController.MoveToActor(actor);
  }

  private void OnPlayerExited(FActor actor) {
    aiController.ClearMoveTarget();
  }

  private void Attack(FActor actor) {
    if (actor is MyTopDownCharacter player) {
      if (player.GetController() is FPlayerController controller) {
        if (controller.GetPlayerState() is PlayerState state) {
          state.UpdateHP(-1);
        }
      }
    }
  }
}
