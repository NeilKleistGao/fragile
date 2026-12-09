using Godot;
using System;

public partial class PlayerAnimator : FAnimator  {
  [Export] public float CurrentSpeed { get; set; }
  [Export] public bool IsAttacking { get; set; }
}
