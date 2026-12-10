#pragma once
#include "Object3D.h"
#include <memory>
#include <string>
#include <vector>

namespace Bonjin { class Camera; }
class MapChipField;

/// <summary>
/// ステージの動かないブロック (当たり判定のあるブロック + 見た目だけの飾りブロック) の表示
/// ・動かないので、ワールド行列は置いたときに1回だけ計算する
/// ・カメラに映っているブロックだけ更新・描画する (視錐台カリング)
/// </summary>
class StageBlockRenderer {
public:
	// マップのブロックと飾りの層から、表示するブロックを作る
	void Build(const MapChipField& mapChipField);
	void Clear();

	// 映っているブロックを選び、そのブロックのカメラ行列だけ更新する
	void Update(Bonjin::Camera* camera);
	// 映っているブロックだけ描画する
	void Draw();

	void DrawImGui();

private:
	struct Block {
		std::unique_ptr<Bonjin::Object3D> model;
		Bonjin::Vector3 center{};    // カリング用の中心
		float radius = 0.0f; // カリング用の半径 (ブロックがすっぽり入る球)
	};

	// 同じ見た目 (テクスチャと色) のブロックはモデルを共有して作る
	std::unique_ptr<Bonjin::Object3D> CreateModel(const std::string& texture, const Bonjin::Vector4& color);
	void AddBlock(const std::string& texture, const Bonjin::Vector4& color, const Bonjin::Vector3& position, float scale);

	std::vector<Block> blocks_;
	std::vector<Bonjin::Object3D*> visibleBlocks_;
	struct ModelTemplate {
		std::string texture;
		Bonjin::Vector4 color{};
		Bonjin::Object3D* model = nullptr;
	};
	std::vector<ModelTemplate> templates_;

	bool isCullingEnabled_ = true;
	float cullMargin_ = 0.5f; // 画面の端で欠けて見えないように、少し外側まで残す
};
