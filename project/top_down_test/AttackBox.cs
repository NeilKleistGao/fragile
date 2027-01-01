using Godot;
using Godot.Collections;

public partial class AttackBox : Faabb {
  [Export] private float knockBackSpeed = 10.0f;
  private Array<EnemyCharacter> attackedEnemies = new();

  public override void _Ready() {
    base._Ready();
    OnActorEntered += OnAttackingEnemy;
  }

  private void OnAttackingEnemy(FActor actor) {
    if (actor is EnemyCharacter enemy && !attackedEnemies.Contains(enemy)) {
      enemy.Damage(1);
      var parent = GetActor() as MyTopDownCharacter;
      enemy.Launch(parent.GetDirection() * knockBackSpeed, false);
      attackedEnemies.Add(enemy);
    }
  }

  public void ResetAttack() {
    attackedEnemies.Clear();
  }
}
