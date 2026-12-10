#define NOMINMAX
#include "ControlGuide.h"
#include "input/Input.h"
#include "input/Gamepad.h"
#include "windows/WinApp.h"
#include "../gameObject/player/Player.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

#ifdef USE_IMGUI
#include "ImGuiManager.h"
#endif

using namespace Bonjin;

namespace {
	const float kScreenWidth = static_cast<float>(WinApp::kClientWidth);
	const float kScreenHeight = static_cast<float>(WinApp::kClientHeight);

	const long kStickThreshold = 12000; // デバイス判定・押下判定に使うスティックの傾き
	const float kOpenSpeed = 8.0f;      // 開閉アニメーションの速さ
	const float kGlowFadeSpeed = 6.0f;  // 押下の光が消える速さ
	const int kFontSize = 16;
	const float kBadgePopDuration = 0.3f;   // 2段ジャンプ回復時のポップ
	const float kBadgeShakeDuration = 0.3f; // 2段ジャンプが使えないのに押したときのシェイク

	// デバイス判定に使うゲームパッドのボタン
	const int kAllPadButtons[] = {
		XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y,
		XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER,
		XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_BACK,
		XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT,
	};

	std::unique_ptr<Sprite> CreateRectSprite(const Vector3& anchor) {
		auto sprite = std::make_unique<Sprite>();
		sprite->Initialize("default.png");
		sprite->SetAnchor(anchor);
		return sprite;
	}

	std::unique_ptr<TextSprite> CreateText(const Vector3& anchor) {
		auto text = std::make_unique<TextSprite>();
		text->Initialize();
		text->SetAnchor(anchor);
		return text;
	}
}

ControlGuide::ControlGuide() = default;
ControlGuide::~ControlGuide() = default;

void ControlGuide::Initialize() {
	panelSprite_ = CreateRectSprite({ 0.0f, 0.0f, 0.0f });
	accentSprite_ = CreateRectSprite({ 0.0f, 0.0f, 0.0f });

	titleText_ = CreateText({ 0.0f, 0.5f, 0.0f });
	titleText_->SetText(L"操作方法", 18, RGB(255, 255, 255));

	deviceText_ = CreateText({ 1.0f, 0.5f, 0.0f });
	hintText_ = CreateText({ 1.0f, 1.0f, 0.0f });

	// PlayerController (HumanPlayerController) の割り当てと合わせる
	rows_.clear();
	AddRow(L"移動",             L"A / D",  L"Lスティック",   { DIK_A, DIK_D }, {}, 1);
	AddRow(L"ジャンプ",         L"Space",  L"A",            { DIK_SPACE }, { XINPUT_GAMEPAD_A });
	AddRow(L"2段ジャンプ",      L"空中でSpace", L"空中でA", { DIK_SPACE }, { XINPUT_GAMEPAD_A });
	doubleJumpRowIndex_ = static_cast<int>(rows_.size()) - 1;
	AddRow(L"ダッシュ",         L"Shift",  L"RB",           { DIK_LSHIFT }, { XINPUT_GAMEPAD_RIGHT_SHOULDER });
	AddRow(L"狙う向き (上/下)", L"W / S",  L"L上下",        { DIK_W, DIK_S }, {}, 2);
	AddRow(L"アンカー発射",     L"J",      L"X",            { DIK_J }, { XINPUT_GAMEPAD_X });
	AddRow(L"アンカー回収",     L"J 長押し", L"X 長押し",   { DIK_J }, { XINPUT_GAMEPAD_X });
	AddRow(L"テレポート",       L"K",      L"B",            { DIK_K }, { XINPUT_GAMEPAD_B });
	AddRow(L"ロックオン撃破",   L"L",      L"Y",            { DIK_L }, { XINPUT_GAMEPAD_Y });

	// 接続されていればゲームパッド表記から始める
	device_ = Gamepad::GetInstance()->IsConnected() ? Device::kGamepad : Device::kKeyboard;
	appliedDevice_ = (device_ == Device::kGamepad) ? Device::kKeyboard : Device::kGamepad;
	ApplyDeviceTexts();

	// 2段ジャンプの状態バッジ
	doubleJumpBadgeBg_ = CreateRectSprite({ 0.5f, 0.5f, 0.0f });
	doubleJumpBadge_ = CreateText({ 0.5f, 0.5f, 0.0f });
	appliedDoubleJumpState_ = -1;
	prevCanAirJump_ = true;
	doubleJumpRecoverPop_ = 0.0f;
	doubleJumpDeniedShake_ = 0.0f;
	ApplyDoubleJumpTexts(true);

	isOpen_ = true;
	openRate_ = 1.0f;
}

void ControlGuide::ApplyDoubleJumpTexts(bool canAirJump) {
	const int state = canAirJump ? 1 : 0;
	if (appliedDoubleJumpState_ == state || doubleJumpRowIndex_ < 0) {
		return;
	}
	appliedDoubleJumpState_ = state;

	// 白で生成し、マテリアルカラーで着色する
	doubleJumpBadge_->SetText(canAirJump ? L"使える" : L"使えない", 14, RGB(255, 255, 255));
	// 使えない間は、操作名の代わりに回復方法を出す
	rows_[doubleJumpRowIndex_].actionText->SetText(
		canAirJump ? L"2段ジャンプ" : L"着地か撃破で回復", kFontSize, RGB(255, 255, 255));
}

bool ControlGuide::IsJumpTriggered() const {
	return Input::GetInstance()->IsTrigger(DIK_SPACE) || Gamepad::GetInstance()->IsTrigger(XINPUT_GAMEPAD_A);
}

void ControlGuide::UpdateDoubleJumpState(const Player* player, float deltaTime) {
	const bool canAirJump = player ? player->CanAirJump() : true;
	const bool inAir = player ? !player->IsOnGround() : false;

	// 回復した瞬間 (着地 / 空中で撃破) にポップ
	if (canAirJump && !prevCanAirJump_) {
		doubleJumpRecoverPop_ = kBadgePopDuration;
	}
	// 前のフレームから使えないのに、空中でジャンプを押した → シェイク
	if (!canAirJump && !prevCanAirJump_ && inAir && IsJumpTriggered()) {
		doubleJumpDeniedShake_ = kBadgeShakeDuration;
	}
	prevCanAirJump_ = canAirJump;

	doubleJumpRecoverPop_ = (std::max)(0.0f, doubleJumpRecoverPop_ - deltaTime);
	doubleJumpDeniedShake_ = (std::max)(0.0f, doubleJumpDeniedShake_ - deltaTime);

	ApplyDoubleJumpTexts(canAirJump);
}

void ControlGuide::AddRow(const std::wstring& action, const std::wstring& keyLabel, const std::wstring& padLabel,
	std::vector<int> keys, std::vector<int> buttons, int stickAxis) {
	Row row;
	row.action = action;
	row.keyLabel = keyLabel;
	row.padLabel = padLabel;
	row.keys = std::move(keys);
	row.buttons = std::move(buttons);
	row.stickAxis = stickAxis;

	row.keycap = CreateRectSprite({ 0.5f, 0.5f, 0.0f });
	row.keyText = CreateText({ 0.5f, 0.5f, 0.0f });
	row.actionText = CreateText({ 0.0f, 0.5f, 0.0f });
	// 白で生成し、マテリアルカラーで着色する
	// (TextSprite::SetText は同じフレームに同じスプライトへ別の内容で2回呼ぶと、
	//  1回目のアップロード用バッファがコマンドリスト実行前に解放されてD3D12エラーになるので、
	//  ApplyDoubleJumpTexts と同じ色・内容にしてキャッシュに当てる)
	row.actionText->SetText(action, kFontSize, RGB(255, 255, 255));

	rows_.push_back(std::move(row));
}

void ControlGuide::DetectDevice() {
	Input* input = Input::GetInstance();
	Gamepad* gamepad = Gamepad::GetInstance();

	// ゲームパッドを触ったか
	if (gamepad->IsConnected()) {
		bool padUsed = std::labs(gamepad->GetLStickX()) > kStickThreshold ||
			std::labs(gamepad->GetLStickY()) > kStickThreshold;
		for (int button : kAllPadButtons) {
			if (padUsed) break;
			padUsed = gamepad->IsTrigger(button);
		}
		if (padUsed) {
			device_ = Device::kGamepad;
			return;
		}
	}

	// キーボードを触ったか
	for (int key = 1; key < 256; ++key) {
		if (input->IsTrigger(key)) {
			device_ = Device::kKeyboard;
			return;
		}
	}
}

void ControlGuide::ApplyDeviceTexts() {
	if (appliedDevice_ == device_) {
		return;
	}
	appliedDevice_ = device_;

	const bool isPad = device_ == Device::kGamepad;
	for (auto& row : rows_) {
		row.keyText->SetText(isPad ? row.padLabel : row.keyLabel, kFontSize, RGB(255, 255, 255));
	}
	deviceText_->SetText(isPad ? L"GAMEPAD" : L"KEYBOARD", 13, RGB(255, 255, 255));
	hintText_->SetText(isPad ? L"[BACK] 操作方法" : L"[Tab] 操作方法", 15, RGB(255, 255, 255));
}

bool ControlGuide::IsRowPressed(const Row& row) const {
	Input* input = Input::GetInstance();
	Gamepad* gamepad = Gamepad::GetInstance();

	for (int key : row.keys) {
		if (input->IsPress(key)) return true;
	}
	for (int button : row.buttons) {
		if (gamepad->IsPress(button)) return true;
	}
	if (row.stickAxis == 1 && std::labs(gamepad->GetLStickX()) > kStickThreshold) return true;
	if (row.stickAxis == 2 && std::labs(gamepad->GetLStickY()) > kStickThreshold) return true;
	return false;
}

Vector2 ControlGuide::GetPanelSize() const {
	return { panelWidth_, headerHeight_ + rowHeight_ * static_cast<float>(rows_.size()) + 8.0f };
}

void ControlGuide::Update(const Player* player, float deltaTime) {
	if (!enabled_) {
		return;
	}

	UpdateDoubleJumpState(player, deltaTime);
	const bool canAirJump = appliedDoubleJumpState_ != 0;
	const bool inAir = player ? !player->IsOnGround() : false;

	// 開閉 (Tab / BACK)
	if (Input::GetInstance()->IsTrigger(DIK_TAB) || Gamepad::GetInstance()->IsTrigger(XINPUT_GAMEPAD_BACK)) {
		isOpen_ = !isOpen_;
	}
	const float target = isOpen_ ? 1.0f : 0.0f;
	if (openRate_ < target) {
		openRate_ = (std::min)(target, openRate_ + deltaTime * kOpenSpeed);
	} else if (openRate_ > target) {
		openRate_ = (std::max)(target, openRate_ - deltaTime * kOpenSpeed);
	}

	DetectDevice();
	ApplyDeviceTexts();

	// --- 配置 ---
	const Vector2 panelSize = GetPanelSize();
	const float alpha = openRate_;
	const float slide = (1.0f - openRate_) * 24.0f; // 閉じるときに下へずらす
	const Vector2 origin = {
		kScreenWidth - margin_.x - panelSize.x,
		kScreenHeight - margin_.y - panelSize.y + slide,
	};

	panelSprite_->SetTranslate(origin);
	panelSprite_->SetSize(panelSize);
	panelSprite_->SetColor({ 0.05f, 0.08f, 0.14f, panelAlpha_ * alpha });
	panelSprite_->Update();

	// 左端のアクセントライン
	accentSprite_->SetTranslate(origin);
	accentSprite_->SetSize({ 3.0f, panelSize.y });
	accentSprite_->SetColor({ 0.40f, 0.86f, 1.0f, 0.9f * alpha });
	accentSprite_->Update();

	const float headerY = origin.y + headerHeight_ * 0.5f + 2.0f;
	titleText_->SetTranslate({ origin.x + 16.0f, headerY });
	titleText_->SetColor({ 1.0f, 0.86f, 0.30f, alpha });
	titleText_->Update();

	deviceText_->SetTranslate({ origin.x + panelSize.x - 14.0f, headerY });
	deviceText_->SetColor({ 0.55f, 0.75f, 0.90f, alpha });
	deviceText_->Update();

	// --- 各行 ---
	const float keycapX = origin.x + 14.0f + keycapWidth_ * 0.5f;
	const float actionX = origin.x + 14.0f + keycapWidth_ + 14.0f;
	for (size_t i = 0; i < rows_.size(); ++i) {
		Row& row = rows_[i];
		const float y = origin.y + headerHeight_ + rowHeight_ * (static_cast<float>(i) + 0.5f);

		const bool isDoubleJumpRow = static_cast<int>(i) == doubleJumpRowIndex_;
		// 2段ジャンプの行が使えない状態か
		const bool isDisabled = isDoubleJumpRow && !canAirJump;

		// 押下の光 (2段ジャンプの行は空中で使えるときだけ光らせる)
		bool pressed = IsRowPressed(row);
		if (isDoubleJumpRow) {
			pressed = pressed && inAir && !isDisabled;
		}
		if (pressed) {
			row.glow = 1.0f;
		} else {
			row.glow = (std::max)(0.0f, row.glow - deltaTime * kGlowFadeSpeed);
		}
		const float g = row.glow;
		const float pop = 1.0f + 0.06f * g;

		// キーキャップ: ふだんは暗い青、押すとシアンに光る。使えない間はグレー
		row.keycap->SetTranslate({ keycapX, y });
		row.keycap->SetSize({ keycapWidth_, keycapHeight_ });
		row.keycap->SetScale({ pop, pop });
		if (isDisabled) {
			row.keycap->SetColor({ 0.18f, 0.18f, 0.20f, 0.70f * alpha });
		} else {
			row.keycap->SetColor({
				0.16f + (0.30f - 0.16f) * g,
				0.22f + (0.80f - 0.22f) * g,
				0.32f + (1.00f - 0.32f) * g,
				(0.85f + 0.15f * g) * alpha });
		}
		row.keycap->Update();

		row.keyText->SetTranslate({ keycapX, y });
		row.keyText->SetScale({ pop, pop });
		if (isDisabled) {
			row.keyText->SetColor({ 0.50f, 0.50f, 0.52f, alpha });
		} else {
			const float keyShade = 1.0f - 0.85f * g; // 光っている間は文字を暗くして読みやすく
			row.keyText->SetColor({ keyShade, keyShade, keyShade + 0.1f * g, alpha });
		}
		row.keyText->Update();

		row.actionText->SetTranslate({ actionX, y });
		if (isDisabled) {
			row.actionText->SetColor({ 1.0f, 0.62f, 0.55f, 0.90f * alpha }); // 回復方法を薄い赤で
		} else {
			row.actionText->SetColor({ 0.88f, 0.92f, 0.96f, (0.85f + 0.15f * g) * alpha });
		}
		row.actionText->Update();

		// --- 2段ジャンプの状態バッジ (行の右端) ---
		if (isDoubleJumpRow) {
			float shakeX = 0.0f;
			if (doubleJumpDeniedShake_ > 0.0f) {
				const float k = doubleJumpDeniedShake_ / kBadgeShakeDuration;
				shakeX = std::sin(doubleJumpDeniedShake_ * 70.0f) * 5.0f * k;
			}
			const float badgePop = 1.0f + 0.35f * (doubleJumpRecoverPop_ / kBadgePopDuration);
			const Vector2 badgePos = {
				origin.x + panelSize.x - 14.0f - badgeWidth_ * 0.5f + shakeX,
				y,
			};
			// 使える: グリーン / 使えない: レッド (シェイク中は白っぽくフラッシュ)
			Vector3 color = canAirJump ? Vector3{ 0.30f, 0.95f, 0.50f } : Vector3{ 1.0f, 0.30f, 0.28f };
			if (doubleJumpDeniedShake_ > 0.0f) {
				const float f = doubleJumpDeniedShake_ / kBadgeShakeDuration * 0.6f;
				color = { color.x + (1.0f - color.x) * f, color.y + (0.85f - color.y) * f, color.z + (0.85f - color.z) * f };
			}

			doubleJumpBadgeBg_->SetTranslate(badgePos);
			doubleJumpBadgeBg_->SetSize({ badgeWidth_, badgeHeight_ });
			doubleJumpBadgeBg_->SetScale({ badgePop, badgePop });
			doubleJumpBadgeBg_->SetColor({ color.x * 0.35f, color.y * 0.35f, color.z * 0.35f, 0.85f * alpha });
			doubleJumpBadgeBg_->Update();

			doubleJumpBadge_->SetTranslate(badgePos);
			doubleJumpBadge_->SetScale({ badgePop, badgePop });
			doubleJumpBadge_->SetColor({ color.x, color.y, color.z, alpha });
			doubleJumpBadge_->Update();
		}
	}

	// 閉じている間に出すヒント (右下)
	hintText_->SetTranslate({ kScreenWidth - margin_.x, kScreenHeight - margin_.y });
	hintText_->SetColor({ 0.85f, 0.92f, 1.0f, 0.85f * (1.0f - openRate_) });
	hintText_->Update();
}

void ControlGuide::Draw() {
	if (!enabled_) {
		return;
	}

	if (openRate_ > 0.0f) {
		panelSprite_->Draw();
		accentSprite_->Draw();
		titleText_->Draw();
		deviceText_->Draw();
		for (auto& row : rows_) {
			row.keycap->Draw();
			row.keyText->Draw();
			row.actionText->Draw();
		}
		if (doubleJumpRowIndex_ >= 0) {
			doubleJumpBadgeBg_->Draw();
			doubleJumpBadge_->Draw();
		}
	}
	if (openRate_ < 1.0f) {
		hintText_->Draw();
	}
}

void ControlGuide::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Control Guide")) {
		ImGui::Checkbox("Enabled", &enabled_);
		ImGui::Checkbox("Open", &isOpen_);
		int device = static_cast<int>(device_);
		if (ImGui::Combo("Device", &device, "Keyboard\0Gamepad\0")) {
			device_ = static_cast<Device>(device);
		}
		ImGui::DragFloat2("Margin", &margin_.x, 1.0f, 0.0f, 400.0f);
		ImGui::DragFloat("Panel Width", &panelWidth_, 1.0f, 150.0f, 600.0f);
		ImGui::DragFloat("Row Height", &rowHeight_, 0.5f, 16.0f, 60.0f);
		ImGui::DragFloat("Header Height", &headerHeight_, 0.5f, 16.0f, 80.0f);
		ImGui::DragFloat("Keycap Width", &keycapWidth_, 0.5f, 30.0f, 200.0f);
		ImGui::DragFloat("Keycap Height", &keycapHeight_, 0.5f, 10.0f, 50.0f);
		ImGui::SliderFloat("Panel Alpha", &panelAlpha_, 0.0f, 1.0f);
		ImGui::DragFloat("Badge Width", &badgeWidth_, 0.5f, 20.0f, 150.0f);
		ImGui::DragFloat("Badge Height", &badgeHeight_, 0.5f, 10.0f, 50.0f);
		ImGui::TreePop();
	}
#endif
}
