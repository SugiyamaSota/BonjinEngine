#pragma once
#include <cassert>
#include <list>
#include <memory>
#include <numbers>

#include "../anchor/anchor.h"
#include "../../logic/Data.h"
#include "../GameObject.h"

#include "Object3D.h"
#include "Line3D.h"
#include "Lightning3D.h"
#include "FrayLine3D.h"

#include "status/PlayerStatusComponent.h"
#include "debug/PlayerDebugger.h"
#include "PlayerAnimator.h"
#include "PlayerClearPerformance.h"
#include "PlayerCommand.h"

class MapChipField;
class BaseEnemy;

namespace Bonjin { class Camera; }

/// <summary>
/// 自キャラ
/// </summary>
class Player : public GameObject {
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(Bonjin::Object3D* model, Bonjin::Camera* camera, const Bonjin::Vector3& position);

	/// <summary>
	/// このフレームの命令を受け取る (Update の前に呼ぶ)
	/// 前のフレームの命令は消してから、渡された命令を順に実行する
	/// </summary>
	void ApplyCommands(const PlayerCommandList& commands);

	/// <summary>
	/// 更新処理 (ApplyCommands で受け取った命令どおりに動く)
	/// </summary>
	void Update();

	// --- 命令の受け口 (IPlayerCommand から呼ばれる) ---
	void RequestMove(LRDirection direction);
	void RequestJump() { request_.jump = true; }
	void RequestAnchorTrigger() { request_.anchorTrigger = true; }
	void RequestAnchorHold() { request_.anchorHold = true; }
	void RequestAnchorAim(AnchorAim aim) { request_.anchorAim = aim; }
	void RequestTeleport() { request_.teleport = true; }
	void RequestDefeatLockedOn() { request_.defeatLockedOn = true; }
	void RequestDash() { request_.dash = true; }

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();

	/// <summary>
	/// アンカーラインの描画処理（描画順序を最後に調整するため個別化）
	/// </summary>
	void DrawAnchorLine();

	/// <summary>
	/// 移動処理
	/// </summary>
	void Move();

protected:
	void OnMapCollision(const CollisionMapInfo& collisionMapinfo) override;

public:
	// モデル表示用の補正を加えて描画行列を更新
	void UpdateModel() override;

	// 描画モデルのワールド変換 (足元合わせ・向き補正込み)
	Bonjin::WorldTransform GetModelWorldTransform() const;
	// 演出用の倍率を掛ける前のモデルのワールド変換
	Bonjin::WorldTransform GetModelBaseWorldTransform() const;
	// 演出用の見た目の大きさの倍率 (当たり判定には影響しない。1.0で通常)
	void SetVisualScale(float scale) { visualScaleMultiplier_ = scale; }
	float GetVisualScale() const { return visualScaleMultiplier_; }
	// 描画モデルの中心(腰のボーン)のワールド座標。スケルトンが無ければ当たり判定の中心
	Bonjin::Vector3 GetModelCenterPosition() const;

	/// <summary>
	/// 床や天井にめり込んでいたら上下に押し出す (出現・テレポート直後用)
	/// </summary>
	void ResolveMapEmbedding();

	/// <summary>
	/// 次のフィールドへ移る (アンカーやテレポートを取り消して指定位置に置き直す。HPなどはそのまま)
	/// 新しいフィールドのマップを読み込んだ後に呼ぶこと
	/// </summary>
	void WarpToField(const Bonjin::Vector3& position);

	Bonjin::Vector3 GetWorldPosition();
	Bonjin::AABB GetAABB();
	void OnCollision(BaseEnemy* enemy);
	bool ConsumeLandingEffectRequest();
	bool HasAnchor() const {
		return anchor_ != nullptr;
	}

	Anchor& GetAnchor() {
		assert(anchor_); // nullではないことを確認
		return *anchor_;
	}

	/// <summary>
	/// アンカーのゲッター (const版)
	/// </summary>
	const Anchor& GetAnchor() const {
		assert(anchor_); // nullではないことを確認
		return *anchor_;
	}

	void SetLockedOnEnemiesList(std::list<BaseEnemy*>* enemiesList) {
		lockedOnEnemies_ = enemiesList;
	}

	void AddLockedOnEnemy(BaseEnemy* enemy) {
		if (lockedOnEnemies_ && enemy) {
			lockedOnEnemies_->push_back(enemy);
		}
	}

	size_t GetLockedOnEnemiesCount() const {
		return lockedOnEnemies_ ? lockedOnEnemies_->size() : 0;
	}

	void RequestHitStop(float duration) {
		if (!enableHitStop_) return;
		hitStopRequested_ = true;
		hitStopDuration_ = duration;
	}

	bool ConsumeHitStopRequest(float& outDuration) {
		if (!hitStopRequested_) return false;
		hitStopRequested_ = false;
		outDuration = hitStopDuration_;
		return true;
	}

	bool ConsumeHitStopRequest() {
		if (!hitStopRequested_) return false;
		hitStopRequested_ = false;
		return true;
	}

	// HP関連
	void ApplyDamage(int damage);
	/// <summary>
	/// ダメージVignette演出を即時キャンセルする（deathPhase移行時など）
	/// </summary>
	void ResetDamageEffect();

	// レベル・経験値関連
	void GainExp(int amount);

	bool IsInvincible() const { return isInvincible_; }

	// 接地しているか
	bool IsOnGround() const { return onGround_; }
	// 空中ジャンプ(2段ジャンプ)がまだ残っているか (着地 / 空中で電撃撃破すると回復)
	bool CanAirJump() const { return canAirJump_; }

	bool IsGoalReached() const { return isGoalReached_; }
	void SetIsGoalReached(bool reached) { isGoalReached_ = reached; }

	/// <summary>
	/// クリア演出(Flair)を開始する。以降はUpdateではなくUpdateClearPerformanceを呼ぶ
	/// </summary>
	void StartClearPerformance();

	/// <summary>
	/// クリア演出の更新 (入力は受け付けず、着地を待ってからFlairを再生する)
	/// </summary>
	void UpdateClearPerformance();

	/// <summary>
	/// クリア演出のFlairが最後まで終わったか
	/// </summary>
	bool IsClearPerformanceFinished() const { return clearPerformance_.IsFinished(); }

	// クリア演出の段階
	using ClearPhase = PlayerClearPhase;
	ClearPhase GetClearPhase() const { return clearPerformance_.GetPhase(); }
	// 今の段階に入ってからの経過時間(秒)
	float GetClearPhaseTimer() const { return clearPerformance_.GetTimer(); }
	// クリア演出のカメラの寄り具合 (0:ふだんの距離 1:寄りの距離)。段階ごとの違いは各段階のクラスが決める
	float GetClearCameraZoom() const { return clearPerformance_.GetCameraZoom(); }
	// ゴールのポータルを雷の色へ近づける割合 (loopProgress: Flairループで寄った回数の進み具合 0~1)
	float GetClearLightningBlend(float loopProgress) const { return clearPerformance_.GetLightningBlend(loopProgress); }
	// アニメーションの再生長さ(秒)。カメラ演出の同期用
	float GetAnimationPlayLength(PlayerAnimator::State state) const { return hasAnimator_ ? animator_.GetClipPlayLength(state) : 0.0f; }
	// Flairループの回数 (カメラの寄りの回数を数える用)
	int GetClearFlairLoopCount() const { return clearPerformance_.GetSettings().flairLoopCount; }
	// テレポートの雷の色 (クリア演出で色を合わせる用)
	const Bonjin::Vector4& GetLightningColor() const { return lightningColor_; }

	// 撃破の命令が来ていたら、ロックオン中の敵をすべて倒す
	void HandleDefeatLockedOnRequest();

	// ロックオン中の敵をすべて倒す
	void RemoveLockedOnEnemies(std::list<BaseEnemy*>& enemies);

	void DrawImGui();

	// 衝突コールバックのオーバーライド
	void OnCollision(Collider* other) override;

	void UpdateWorldTransform() { model_->Update(worldTransform_, camera_); }

	// ステータス関連
	const PlayerStatusData& GetFinalStatus() const { return statusComponent_.GetFinalStatus(); }
	const PlayerRuntimeStatus& GetRuntimeStatus() const { return statusComponent_.GetRuntimeStatus(); }
	int GetBuffStack(BuffType type) const { return statusComponent_.GetBuffStack(type); }

	// アンカーストック・リチャージ関連
	int GetAnchorStock() const { return anchorStock_; }
	int GetMaxAnchorStock() const { return kMaxAnchorStock; }
	float GetAnchorRechargeTimer() const { return anchorRechargeTimer_; }
	void AddAnchorRechargeProgress(float seconds);
	void RestoreAnchorStock(int count = 1);

	/// <summary>
	/// アンカー入力時のストック表示要求を取得して消費する
	/// </summary>
	/// <param name="outDenied">ストック不足で発射できなかった場合 true</param>
	bool ConsumeAnchorIndicatorRequest(bool& outDenied) {
		if (!anchorIndicatorRequested_) return false;
		anchorIndicatorRequested_ = false;
		outDenied = anchorShootDenied_;
		anchorShootDenied_ = false;
		return true;
	}

private:

	static inline const float kAcceleration = 0.010f;
	static inline const float kAttenuation = 0.8f;
	// 走りの最高速度は player_status.json の move_speed (GetRunSpeedLimit)

	static inline const float kAccelerationInAir = 0.010f;

	//旋回関連
	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;
	static inline const float kTimeTurn = 0.3f;

	//ジャンプ初速
	static inline const float kJumpAcceleration = 0.32f;

	// --- 2段ジャンプ ---
	// 2段ジャンプの初速 (落下中でも上書きで跳ぶ)
	static inline const float kDoubleJumpVelocity = 0.28f;
	// 地上ジャンプ後、2段ジャンプを受け付けるまでのクールダウン(秒)
	static inline const float kDoubleJumpCooldown = 0.15f;
	// 空中ジャンプが使えるか (着地 / 空中で電撃撃破すると回復)
	bool canAirJump_ = true;
	// 2段ジャンプ受付までの残り時間
	float doubleJumpCooldownTimer_ = 0.0f;
	// 2段ジャンプ(宙返り)アニメの残り時間。0より大きい間は宙返りを再生する
	float doubleJumpAnimTimer_ = 0.0f;
	// ライダーキックアニメの残り時間。0より大きい間はキックのポーズにする (攻撃テレポートのたびに延びる)
	float kickAnimTimer_ = 0.0f;
	// 前フレームにジャンプ命令が来ていたか (押した瞬間の判定用)
	bool wasJumpRequested_ = false;

	// --- 当たり判定 ---
	// 衝突後処理の数値
	static inline const float kAttenuationTop = 0.5f;
	static inline const float kAttenuationWall = 0.5f;

	static inline const float kKnockbackUpPower = 0.15f;
	static inline const float kKnockbackPower = 0.15f;

	bool landingEffectRequested_ = false;

	bool isKnockedBack_ = false;
	float knockbackTimer_ = 0.0f;
	static inline const float kKnockbackTime = 1.0f;
	static inline const float kKnockbackAttenuation = 0.95f;

	bool isInvincible_ = false;
	float invincibleTimer_ = 0.0f;
	static inline const float kInvincibleTime = 1.5f;

	// 当たり判定 (見た目のロボットに合わせる)
	// 高さ: モデルの身長(約1.0) * 見た目の倍率 → 約2マス
	// 幅  : 横から見た体の厚み(約0.19*3.8≒0.72)に、走りで手足が前後に振れる分を足したもの
	static inline const float kHeight = 3.8f;
	static inline const float kWidth = 1.0f;

	// プレイヤーモデルの見た目補正 (モデルは足元原点・高さ約1.0)
	// モデルの身長が約1.0なので、当たり判定の高さと同じ倍率にすると身長が当たり判定と一致する
	float modelScale_ = kHeight;
	// 足元を当たり判定の底に合わせる
	float modelOffsetY_ = -kHeight / 2.0f;
	// モデルは+Z(奥)向きなので、回転0で右(+X)を向くよう90度回す
	float modelRotateYOffset_ = std::numbers::pi_v<float> / 2.0f;

	// モデルのアニメーション
	PlayerAnimator animator_;
	bool hasAnimator_ = false;

	// --- クリア演出 (段階ごとの振る舞いは PlayerClearPerformance の各段階のクラスが持つ) ---
	PlayerClearPerformance clearPerformance_;

	// 演出用の見た目の大きさの倍率 (当たり判定には影響しない)
	float visualScaleMultiplier_ = 1.0f;
	// この速さ以上で走りアニメーションにする
	float runAnimationSpeedThreshold_ = 0.01f;

	// このフレームに受け取った命令 (どのボタンかではなく、何をしたいか)
	struct ActionRequest {
		bool moveRight = false;
		bool moveLeft = false;
		bool dash = false;
		bool jump = false;
		bool jumpTrigger = false; // ジャンプ命令が来始めたフレーム (ApplyCommands で計算)
		bool anchorTrigger = false;
		bool anchorHold = false;
		AnchorAim anchorAim = AnchorAim::kStraight;
		bool teleport = false;
		bool defeatLockedOn = false;
	};
	ActionRequest request_;

	// --- アンカー関連 ---
	static constexpr float kAnchorSpeed = 0.1f; // アンカーの初速の大きさ

	// --- アンカー ---
	std::unique_ptr<Anchor> anchor_;
	std::unique_ptr<Bonjin::Line3D> anchorLine_;
	Bonjin::Vector4 lineColor_ = { 0.5f, 0.85f, 1.f, 0.5f };
	void ShootAnchor();

	// アンカーストック管理
	static inline const int kMaxAnchorStock = 3;
	int anchorStock_ = kMaxAnchorStock;
	float anchorRechargeTimer_ = 0.0f;

	// アンカーストック表示（頭上インジケーター）要求
	bool anchorIndicatorRequested_ = false;
	bool anchorShootDenied_ = false;

	// ストック回復時の光沢リング演出
	void UpdateStockGainEffect();
	int prevAnchorStockForFx_ = kMaxAnchorStock;
	bool enableStockGainRing_ = true;
	Bonjin::Vector4 stockGainRingColor_ = { 0.0f, 0.1f, 1.0f, 1.0f }; // 頭上インジケーターのグリーンに合わせる
	float stockGainRingScale_ = 7.5f;
	float stockGainRingLifeTime_ = 0.3f;
	float stockGainRingIntensity_ = 10.0f;
	float stockGainRingSpin_ = 20.0f;          // ハイライトが輪に沿って回る速さ

	// ストック0時の「エンジンショート」演出
	void UpdateShortCircuitEffect();
	bool enableShortCircuit_ = true;
	float shortCircuitTimer_ = 0.0f;           // 次のバチッまでの残り時間
	float shortCircuitIntervalMin_ = 0.02f;
	float shortCircuitIntervalMax_ = 0.12f;
	float shortCircuitArcChance_ = 0.5f;       // 小さな放電アークを伴う確率
	int shortCircuitSparkCount_ = 14;
	float shortCircuitBodyBrightness_ = 0.3f;  // ショート中の本体の明るさ (1.0で通常)
	float shortCircuitFadeSpeed_ = 6.0f;       // 暗転/復帰の速さ
	float currentBodyBrightness_ = 1.0f;
	float shortCircuitSparkSpeed_ = 4.5f;
	Bonjin::Vector4 shortCircuitSparkColor_ = { 1.0f, 0.55f, 0.15f, 1.0f };  // オレンジの火花
	Bonjin::Vector4 shortCircuitArcColor_ = { 1.0f, 0.25f, 0.2f, 1.0f };     // 赤い放電

	// アンカー回収用（長押し判定・ほつれ演出）
	float anchorHoldTimer_ = 0.0f;
	static inline const float kAnchorHoldTime = 0.35f;

	std::unique_ptr<Bonjin::FrayLine3D> frayLineEffect_;
	float frayTimer_ = 0.0f;
	static inline const float kFrayDuration = 0.45f;
	Bonjin::Vector3 lastAnchorRetractPos_{};
	bool isFrayActive_ = false;

	// アンカー回収時のフェードアウト表示用モデル
	std::unique_ptr<Bonjin::Object3D> retractAnchorModel_;
	Bonjin::WorldTransform retractAnchorTransform_{};

	// ロックオンされた敵のリストへのポインタ
	std::list<BaseEnemy*>* lockedOnEnemies_ = nullptr;

	PlayerStatusComponent statusComponent_;

	// デバッグ表示・操作 (ImGui)
	PlayerDebugger debugger_;

	bool isGoalReached_ = false;

	// 順次テレポート用
	std::list<Bonjin::Vector3> teleportQueue_;
	float teleportTimer_ = 0.0f;
	float teleportInterval_ = 0.15f;
	// 電撃で敵へテレポートするときの、敵の中心からのずらし (左上)
	// 敵(2x2)のすぐ左に、足元が敵の頭の高さになる位置。天井にめり込む場合は ResolveMapEmbedding で下へ押し出す
	Bonjin::Vector3 teleportOffsetFromEnemy_ = { -1.5f, 2.9f, 0.0f };

	// テレポート直後の滞空（急落下防止）
	void StartPostTeleportFloat();
	// 攻撃テレポート時のライダーキックアニメを開始 (キック中なら時間だけ延ばす)
	void StartTeleportKickAnimation();
	float postTeleportFloatTimer_ = 0.0f;
	float postTeleportFloatDuration_ = 0.2f;

	// GPU雷霆テレポートエフェクト用
	void EmitTeleportLightning(const Bonjin::Vector3& start, const Bonjin::Vector3& end);
	Bonjin::Vector3 lastTeleportStartPos_{};
	bool enableTeleportLightning_ = true;
	Bonjin::Vector4 lightningCoreColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Bonjin::Vector4 lightningColor_ = { 0.3f, 0.7f, 1.0f, 1.0f };
	float lightningShowDuration_ = 1.0f;
	float lightningBoltRadius_ = 0.35f;
	float lightningBoltScale_ = 0.22f;
	int lightningSubdivisions_ = 7;
	int lightningMainBranches_ = 3;
	int lightningSparksPerSegment_ = 2;
	int lightningImpactSparks_ = 80;
	int lightningStartSparks_ = 25;
	float lightningIntensity_ = 3.5f;
	float lightningSparkSpeed_ = 7.0f;

	// ヒットストップ演出用
	bool hitStopRequested_ = false;
	bool enableHitStop_ = true;
	float hitStopDuration_ = 0.05f;
	float teleportMidHitStopDuration_ = 0.05f;    // 連続テレポート途中
	float teleportFinishHitStopDuration_ = 0.3f;  // 連続テレポート終了時（フィニッシュ）

	// ダメージVignette演出用
	float damageEffectTimer_ = 0.0f;
	static inline const float kDamageEffectMaxTime = 0.5f;
	// ダメージ直後のビネットの大きさ（小さいほど画面の端が赤く覆われる）
	static inline const float kDamageVignetteStartScale = 3.0f;
	// 演出の最後に戻すビネットの大きさの下限
	static inline const float kDamageVignetteMinEndScale = 24.0f;
	bool wasVignette_ = false;
	Bonjin::Vector3 origVignetteColor_ = { 0.0f, 0.0f, 0.0f };
	float origVignetteScale_ = 16.0f;
	float origVignettePower_ = 0.8f;

	// テレポートラジアルブラー演出用
	bool enableTeleportBlur_ = true;
	float teleportBlurTimer_ = 0.0f;
	float teleportBlurMaxTime_ = 0.2f;
	float teleportBlurWidth_ = 0.025f;

	// テレポートカメラシェイク演出用
	bool enableTeleportShake_ = true;
	float teleportShakeIntensity_ = 0.3f;
	float teleportShakeDuration_ = 0.08f;
	float lockonTeleportShakeIntensity_ = 0.5f;
	float lockonTeleportShakeDuration_ = 0.1f;

	// dash
	// ダッシュバーストの速さ
	static inline const float kDashBurstSpeed_ = 0.2995f;
	// ダッシュバーストの持続時間
	static inline const float kDashBurstTime_ = 0.15f;
	// ダッシュの最高速度は player_status.json の dash_speed (GetRunSpeedLimit)

	float dashBurstTimer_ = 0.0f; // 0より大きい間は踏み込み中
	bool isDashing_ = false;      // 長押しでダッシュ状態になっているか
	bool wasDashPressed_ = false; // 前のフレームで押していたか (押した瞬間の判定用)

	/// <summary>
	/// ダッシュの更新 (押した瞬間に踏み込み、そのまま押し続けるとダッシュ状態)
	/// </summary>
	void UpdateDash();

	// 今の走りの最高速度 (ダッシュ状態なら速くなる。値はステータスから取るのでバフが効く)
	float GetRunSpeedLimit() const {
		const PlayerStatusData& status = statusComponent_.GetFinalStatus();
		return isDashing_ ? status.dashSpeed : status.moveSpeed;
	}

	void ExecuteTeleport();
};
