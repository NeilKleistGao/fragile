using Godot;
using System;

public partial class HpWidget : FWidget {
  [Export] private ProgressBar bar;

  public void SetHP(int hp) {
    bar.Value = hp;
  }
}
