#pragma once
#include "../interface/BaseScene.h" // ISceneをインクルード

#include "Animation.h"
#include "Skeleton.h"
#include "Object3D.h"
#include "SkeletonDebugRenderer.h"
#include "SkyBox.h"
#include "Sprite.h"
#include"ParticleManager.h"
#include "TextSprite.h"
#include "GpuParticleManager.h"

enum class TestPhase {
	kStart,
	kPlay,
	kGoal,
};

class TestScene : public Bonjin::LegacyBaseScene<TestPhase>
{
public:
	// --- オーバーライド関数 --- 
	virtual ~TestScene() = default;

	void Initialize(Bonjin::Camera* camera) override;

	void Unload()override;

	void Update(float deltaTime) override;

	void Draw() override;

	Bonjin::SceneType GetNextScene() const override;

	void DrawSceneImGui() override;

	const char* GetSceneName()const override {
		return "TestScene";
	}

private:
	// --- ゲーム固有の変数 ---
	// テストモデルspher
	std::unique_ptr<Bonjin::Object3D> testModel_ = nullptr;

	// 
	std::unique_ptr<Bonjin::SkyBox> testSkyBox_ = nullptr;

	// テストモデルcube
	std::unique_ptr<Bonjin::Object3D> testCube_ = nullptr;
	Bonjin::Animation cubeAnimation_{};
	Bonjin::Skeleton cubeSkeleton_{};
	std::unique_ptr<Bonjin::SkeletonDebugRenderer> skeletonDebugRenderer_ = nullptr;
	Bonjin::Matrix4x4 animatedModelWorldMatrix_{};
	float animationTime_ = 0.0f;

	std::unique_ptr<Bonjin::Sprite> testSprite_ = nullptr;

	Bonjin::ParticleManager* particleManager_ = nullptr;
	Bonjin::ParticleConfig ringEffect_;

	std::unique_ptr<Bonjin::TextSprite> testTextSprite_ = nullptr;
	char textBuffer_[256] = {};

private:	// デバッグ用ポストエフェクト変数
	float damageTimer_ = 0.0f;
	bool isLowHP_ = false;
	bool isPaused_ = false;
	bool isManualPostEffect_ = false;

	// デジタルディゾルブ検証用
	bool isDigitalDissolveActive_ = false;
	bool isDigitalDissolveAuto_ = false;
	float digitalTransitionTimer_ = -1.0f; // ワンショット遷移タイマー
	float digitalDissolveThreshold_ = 0.5f;
	float digitalDissolveEdgeWidth_ = Bonjin::kTransitionDissolveEdgeWidth;
	Bonjin::Vector3 digitalDissolveEdgeColor_ = Bonjin::kTransitionEdgeColor; // 電子ネオンシアン

private:
	// --- ゲーム固有の関数 ---
};
