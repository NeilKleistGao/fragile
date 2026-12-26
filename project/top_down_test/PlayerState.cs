using Godot;
using System;

public partial class PlayerState : FPlayerState {
  [Export] private PackedScene hpBarWidget;
  [Export] private int maxHP = 3;
  private int currentHP = 0;

  private HpWidget widget;

  [Signal]
  public delegate void OnHealthBecomeZeroEventHandler();
  
  public override void _Ready() {
    base._Ready();
    widget = hpBarWidget.Instantiate<HpWidget>();
    UpdateHP(maxHP);
    FWorld.GetCurrentWorld().AddUiWidget(widget);
  }

  public void UpdateHP(int delta) {
    currentHP = Mathf.Clamp(currentHP + delta, 0, maxHP);
    widget.SetHP(currentHP);

    if (currentHP == 0) {
      EmitSignalOnHealthBecomeZero();
    }
  }
}
