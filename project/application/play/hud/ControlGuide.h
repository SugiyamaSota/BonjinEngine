#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Sprite.h"
#include "TextSprite.h"
#include "Vector.h"

class Player;

/// <summary>
/// 画面右下に表示する操作説明パネル
/// ・最後に触った入力デバイス (キーボード / ゲームパッド) に合わせて表記を自動で切り替える
/// ・押している操作のキー表示を光らせる
/// ・2段ジャンプは「使える / 使えない」をバッジで表示する
/// ・Tabキー / BACKボタンで開閉できる (閉じている間は小さなヒントだけ出す)
/// </summary>
class ControlGuide {
public:
	ControlGuide();
	~ControlGuide();

	void Initialize();
	// player: 2段ジャンプの状態表示に使う (nullptrなら「使える」扱い)
	void Update(const Player* player, float deltaTime);
	void Draw();
	void DrawImGui();

	// 表示の有効/無効 (デモモードなどで丸ごと消す用)
	void SetEnabled(bool enabled) { enabled_ = enabled; }
	bool IsEnabled() const { return enabled_; }

private:
	enum class Device {
		kKeyboard,
		kGamepad,
	};

	// 1行分の操作
	struct Row {
		std::wstring action;      // 操作名
		std::wstring keyLabel;    // キーボード表記
		std::wstring padLabel;    // ゲームパッド表記
		std::vector<int> keys;    // 押下判定に使うDIKキー
		std::vector<int> buttons; // 押下判定に使うXINPUTボタン
		int stickAxis = 0;        // 0:なし 1:左右 2:上下 (スティックでの押下判定)

		std::unique_ptr<Bonjin::Sprite> keycap;
		std::unique_ptr<Bonjin::TextSprite> keyText;
		std::unique_ptr<Bonjin::TextSprite> actionText;
		float glow = 0.0f;        // 押下時の光 (0~1)
	};

	std::vector<Row> rows_;
	std::unique_ptr<Bonjin::Sprite> panelSprite_;
	std::unique_ptr<Bonjin::Sprite> accentSprite_;
	std::unique_ptr<Bonjin::TextSprite> titleText_;
	std::unique_ptr<Bonjin::TextSprite> deviceText_;
	std::unique_ptr<Bonjin::TextSprite> hintText_;

	// --- 2段ジャンプの状態表示 ---
	int doubleJumpRowIndex_ = -1;
	std::unique_ptr<Bonjin::Sprite> doubleJumpBadgeBg_;     // バッジの背景
	std::unique_ptr<Bonjin::TextSprite> doubleJumpBadge_;   // 「使える」/「使えない」
	int appliedDoubleJumpState_ = -1;               // テキスト再生成の判定用 (0:使えない 1:使える)
	bool prevCanAirJump_ = true;
	float doubleJumpRecoverPop_ = 0.0f;             // 回復した瞬間のポップ
	float doubleJumpDeniedShake_ = 0.0f;            // 使えないのに押したときのシェイク
	float badgeWidth_ = 68.0f;
	float badgeHeight_ = 20.0f;

	Device device_ = Device::kKeyboard;
	Device appliedDevice_ = Device::kGamepad; // テキスト再生成の判定用 (初回は必ず再生成させる)
	bool enabled_ = true;
	bool isOpen_ = true;
	float openRate_ = 1.0f; // 開閉アニメーション (0:閉 1:開)

	// 配置・外観パラメータ
	Bonjin::Vector2 margin_ = { 20.0f, 20.0f }; // 画面右下からの余白
	float panelWidth_ = 340.0f;
	float rowHeight_ = 28.0f;
	float headerHeight_ = 34.0f;
	float keycapWidth_ = 104.0f;
	float keycapHeight_ = 22.0f;
	float panelAlpha_ = 0.72f;

	void AddRow(const std::wstring& action, const std::wstring& keyLabel, const std::wstring& padLabel,
		std::vector<int> keys, std::vector<int> buttons, int stickAxis = 0);
	void DetectDevice();
	void ApplyDeviceTexts();
	bool IsRowPressed(const Row& row) const;
	bool IsJumpTriggered() const;
	void UpdateDoubleJumpState(const Player* player, float deltaTime);
	void ApplyDoubleJumpTexts(bool canAirJump);
	Bonjin::Vector2 GetPanelSize() const;
};
