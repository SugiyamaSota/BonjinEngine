#include "BuffItem.h"
#include "../../logic/CollisionConfig.h"
#include <cmath>

using namespace Bonjin;

Vector4 BuffItem::GetBuffColor(BuffType type) {
	switch (type) {
	case BuffType::kSpeedUp:    return { 0.3f, 0.8f, 1.0f, 1.0f }; // 水色
	case BuffType::kRechargeUp: return { 1.0f, 0.85f, 0.2f, 1.0f }; // 黄色
	case BuffType::kMaxHpUp:    return { 1.0f, 0.35f, 0.45f, 1.0f }; // 赤
	default:                    return { 1.0f, 1.0f, 1.0f, 1.0f };
	}
}

void BuffItem::Initialize(Camera* camera, const Vector3& position, BuffType type) {
	type_ = type;
	isCollected_ = false;
	time_ = 0.0f;
	basePosition_ = position;

	itemModel_ = std::make_unique<Object3D>();
	itemModel_->CreateModel(ModelBuilder::ModelType::kCube, "resources/textures/default.png");
	itemModel_->SetEnableEnableEnvironmentMap(false);
	itemModel_->SetColor(GetBuffColor(type_));

	GameObjectInitConfig config;
	config.physicsType = PhysicsType::kNone;
	config.hasCollider = true;
	config.categoryAttr = kAttributeItem;
	config.collisionMask = kAttributePlayer;
	config.tag = "BuffItem";

	GameObject::Initialize(itemModel_.get(), camera, position, config);
	SetWidth(kColliderSize);
	SetHeight(kColliderSize);

	modelTransform_ = InitializeWorldTransform();
	modelTransform_.scale = { kModelScale, kModelScale, kModelScale };
	modelTransform_.rotate = { 0.6f, 0.0f, 0.6f }; // 角を見せて立方体と分かるように傾ける
	modelTransform_.translate = basePosition_;
	itemModel_->Update(modelTransform_, camera_);
}

void BuffItem::Update(float deltaTime) {
	if (isCollected_) {
		return;
	}
	time_ += deltaTime;

	// 当たり判定の更新 (GameObject::Update は worldTransform_ でモデルを更新するので、後で上書きする)
	GameObject::Update();

	modelTransform_.rotate.y = time_ * kSpinSpeed;
	modelTransform_.translate = basePosition_;
	modelTransform_.translate.y += std::sin(time_ * kFloatSpeed) * kFloatHeight;
	if (itemModel_ && camera_) {
		itemModel_->Update(modelTransform_, camera_);
	}
}

void BuffItem::Draw() const {
	if (isCollected_) {
		return;
	}
	GameObject::Draw();
}
