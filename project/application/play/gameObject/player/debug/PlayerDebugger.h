#pragma once

class Player;

/// <summary>
/// プレイヤーのデバッグ表示・操作をまとめるクラス (ImGui)
/// </summary>
class PlayerDebugger
{
public:

	PlayerDebugger() = default;
	~PlayerDebugger() = default;

	/// <summary>
	/// Player のツリーノードの中身を描画する
	/// </summary>
	void DrawImGui(Player& player);

private:
	// 位置・接地状態・サイズ
	void DrawTransformInfo(const Player& player);
	// ステータス (Base / Runtime)
	void DrawStatusInfo(const Player& player);
	// ステータス操作ボタン
	void DrawStatusButtons(Player& player);

	// 「経験値を指定して獲得」で使う量
	int expAmount_ = 10;
};
