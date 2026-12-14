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
	// 前に作ったブロックは捨てずに使い回す (フィールド切り替えでGPUバッファを作り直すと重いため)
	void Build(const MapChipField& mapChipField);
	// ブロックをすべて破棄する (使い回し用に取っておいたものも含む)
	void Clear();

	// 映っているブロックを選び、そのブロックのカメラ行列だけ更新する
	void Update(Bonjin::Camera* camera);
	// 映っているブロックだけ描画する
	void Draw();

	void DrawImGui();

private:
	struct Block {
		std::unique_ptr<Bonjin::Object3D> model;
		size_t templateIndex = 0;    // どの見た目 (templates_ の何番目) か
		Bonjin::Vector3 center{};    // カリング用の中心
		float radius = 0.0f; // カリング用の半径 (ブロックがすっぽり入る球)
	};

	// 見た目 (テクスチャと色) ごとの元になるモデル。頂点・テクスチャ・マテリアルをブロックと共有する (描画はしない)
	struct ModelTemplate {
		std::string texture;
		Bonjin::Vector4 color{};
		std::unique_ptr<Bonjin::Object3D> model;
		std::vector<std::unique_ptr<Bonjin::Object3D>> pool; // 今は使っていない、使い回せるブロック
	};

	// 見た目に合う templates_ の番号を返す (無ければ作る)
	size_t FindOrCreateTemplate(const std::string& texture, const Bonjin::Vector4& color);
	void AddBlock(const std::string& texture, const Bonjin::Vector4& color, const Bonjin::Vector3& position, float scale);

	std::vector<Block> blocks_;
	std::vector<Bonjin::Object3D*> visibleBlocks_;
	std::vector<ModelTemplate> templates_;

	bool isCullingEnabled_ = true;
	float cullMargin_ = 0.5f; // 画面の端で欠けて見えないように、少し外側まで残す
};
