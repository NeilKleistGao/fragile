using Godot;
using Godot.Collections;

public partial class MyTopDownCharacter : FCharacter {
  private Timer damageTimer;
  private AnimatedSprite2D sprite;
  private FTopDownMovementComponent movementComponent;
  private PlayerAnimator animator;
  private FInputComponent inputComponent;
  private PlayerState state;
  private AttackBox attackBox;
  private bool isDead = false;

  private Array<EnemyCharacter> enemies = new();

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
      Die();
    }
  }

  private void Die() {
    if (isDead) {
      return;
    }
    
    isDead = true;
    enemies.Clear();
    damageTimer.Stop();
    var aabb = movementComponent.GetAabb();
    aabb.SetCollisionMode(FCollider.CollisionModeEnum.NoCollision);
    inputComponent.DisableInput();
    animator.OnAnimationPlayFinished += QuitLevel;
    animator.PlayAnimation("die", 1.0f, false);
  }

  private void Attack(FEnhancedInput.InputEventType type, float strength) {
    if (type == FEnhancedInput.InputEventType.Started) {
      animator.IsAttacking = true;
    }
  }

  private void OnFrameEvent(StringName name, Variant data) {
    if (name == "start_attack") {
      attackBox.SetCollisionMode(FCollider.CollisionModeEnum.QueryOnly);
      inputComponent.DisableInput();
    }
    else if (name == "end_attack") {
      attackBox.SetCollisionMode(FCollider.CollisionModeEnum.NoCollision);
      attackBox.ResetAttack();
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
    damageTimer = GetChild<Timer>();
    attackBox = GetChild<AttackBox>();
    var aabb = movementComponent.GetAabb();
    aabb.OnActorCollisionStarted += OnCollisionStarted;
    aabb.OnActorCollisionEnded += OnCollisionEnded;
    animator.OnFrameEvent += OnFrameEvent;
    damageTimer.Timeout += OnDamageTimerTimeout;

    // FIXME: should we move the control to the enter tree?
    Callable.From(() => {
      var controller = GetController() as FPlayerController;
      state = controller.GetPlayerState() as PlayerState;
      state.OnHealthBecomeZero += Die;
    }).CallDeferred();
  }

  public override void _PhysicsProcess(double delta) {
    animator.CurrentSpeed = movementComponent.GetCurrentSpeed();
    var direction = GetDirection();
    animator.SetBlendSpace2DParameter("idle", direction);
    animator.SetBlendSpace2DParameter("move", direction);
    animator.SetBlendSpace2DParameter("attack", direction);
    if (direction == Vector2.Left) {
      sprite.FlipH = true;
    }
    else if (direction == Vector2.Right) {
      sprite.FlipH = false;
    }
  }

  private void OnDamageTimerTimeout() {
    if (!isDead && enemies.Count > 0) {
      Damage();
    }
  }

  private void Damage() {
    int sum = enemies.Count;
    state.UpdateHP(-sum);
    damageTimer.Start();
  }

  private void OnCollisionStarted(FActor actor) {
    if (isDead) {
      return;
    }
    if (actor is EnemyCharacter enemy && !enemies.Contains(enemy)) {
      enemies.Add(enemy);
      if (damageTimer.IsStopped()) {
        Damage();
      }
    }
  }

  private void OnCollisionEnded(FActor actor) {
    if (actor is EnemyCharacter enemy) {
      enemies.Remove(enemy);
    }
  }
}
