using Godot;

public partial class AttackBox : Faabb {
  [Export] private float knockBackSpeed = 10.0f;

  public override void _Ready() {
    base._Ready();
    OnActorEntered += OnAttackingEnemy;
  }

  private void OnAttackingEnemy(FActor actor) {
    if (actor is EnemyCharacter enemy) {
      enemy.Damage(1);
      var parent = GetActor() as MyTopDownCharacter;
      enemy.Launch(parent.GetDirection() * knockBackSpeed, false);
    }
  }
}
