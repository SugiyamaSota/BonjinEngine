#include "StageBlockRenderer.h"
#include "MapChipField.h"
#include "Camera.h"
#include "ImGuiManager.h"

#include <array>
#include <cmath>

using namespace Bonjin;

namespace {

constexpr const char* kBlockTexture = "resources/textures/block_metal.png";
constexpr float kCubeHalfSize = 1.0f; // キューブモデルの半分の大きさ (マップの1マス = 2.0)

// 視錐台の面 (ax + by + cz + d >= 0 が内側)
struct FrustumPlane {
	float a, b, c, d;
};

// ビュープロジェクション行列から視錐台の左右上下と手前の5面を取り出す
// (行ベクトル × 行列 の形なので、行列の列を組み合わせる)
std::array<FrustumPlane, 5> ExtractFrustumPlanes(const Matrix4x4& m) {
	auto column = [&m](int c) { return std::array<float, 4>{ m.m[0][c], m.m[1][c], m.m[2][c], m.m[3][c] }; };
	const auto c0 = column(0), c1 = column(1), c2 = column(2), c3 = column(3);
	auto make = [](const std::array<float, 4>& p) {
		const float length = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
		const float inv = length > 0.0f ? 1.0f / length : 0.0f;
		return FrustumPlane{ p[0] * inv, p[1] * inv, p[2] * inv, p[3] * inv };
	};
	return {
		make({ c3[0] + c0[0], c3[1] + c0[1], c3[2] + c0[2], c3[3] + c0[3] }), // 左
		make({ c3[0] - c0[0], c3[1] - c0[1], c3[2] - c0[2], c3[3] - c0[3] }), // 右
		make({ c3[0] + c1[0], c3[1] + c1[1], c3[2] + c1[2], c3[3] + c1[3] }), // 下
		make({ c3[0] - c1[0], c3[1] - c1[1], c3[2] - c1[2], c3[3] - c1[3] }), // 上
		make({ c2[0], c2[1], c2[2], c2[3] }),                                 // 手前 (D3Dは 0 <= z)
	};
}

bool IsSphereVisible(const std::array<FrustumPlane, 5>& planes, const Vector3& center, float radius) {
	for (const FrustumPlane& p : planes) {
		if (p.a * center.x + p.b * center.y + p.c * center.z + p.d < -radius) {
			return false;
		}
	}
	return true;
}

}

void StageBlockRenderer::Build(const MapChipField& mapChipField) {
	// 今のブロックは捨てずに、見た目ごとの置き場へ戻して使い回す
	for (Block& block : blocks_) {
		templates_[block.templateIndex].pool.push_back(std::move(block.model));
	}
	blocks_.clear();
	visibleBlocks_.clear();

	const uint32_t vertical = mapChipField.GetNumBlockVirtical();
	const uint32_t horizontal = mapChipField.GetNumBlockHorizontal();
	const Vector4 white = { 1.0f, 1.0f, 1.0f, 1.0f };

	// 当たり判定のあるブロック
	for (uint32_t i = 0; i < vertical; ++i) {
		for (uint32_t j = 0; j < horizontal; ++j) {
			if (mapChipField.GetMapChipTypeByIndex(j, i) == MapChipType::kBlock) {
				AddBlock(kBlockTexture, white, mapChipField.GetMapChipPositionByIndex(j, i), 1.0f);
			}
		}
	}

	// 見た目だけの飾りブロック (奥にずらして置く)
	//   padding がある層はマップの外側 (マイナスのマスや右端・下端より先) にも置く
	for (const DecorationLayerData& layer : mapChipField.GetDecorations()) {
		const int pad = layer.padding;
		const int maxRows = static_cast<int>(vertical) + pad * 2;
		const int maxCols = static_cast<int>(horizontal) + pad * 2;
		for (int i = 0; i < static_cast<int>(layer.cells.size()) && i < maxRows; ++i) {
			const auto& row = layer.cells[i];
			for (int j = 0; j < static_cast<int>(row.size()) && j < maxCols; ++j) {
				if (!row[j]) {
					continue;
				}
				// マップのマス番号 (外側はマイナスやマップの大きさ以上になる)
				const float x = static_cast<float>(j - pad);
				const float y = static_cast<float>(i - pad);
				const Vector3 position = {
					MapChipField::kBlockWidth * x,
					MapChipField::kBlockHeight * (static_cast<float>(vertical) - 1.0f - y),
					layer.z,
				};
				AddBlock(layer.texture, layer.color, position, layer.scale);
			}
		}
	}

	// 余ったブロックは置き場に残しておく (次のフィールドで数が増えたときに使う。Clear で破棄)
	visibleBlocks_.reserve(blocks_.size());
}

void StageBlockRenderer::Clear() {
	blocks_.clear();
	visibleBlocks_.clear();
	templates_.clear();
}

size_t StageBlockRenderer::FindOrCreateTemplate(const std::string& texture, const Vector4& color) {
	for (size_t i = 0; i < templates_.size(); ++i) {
		const ModelTemplate& t = templates_[i];
		if (t.texture == texture && t.color.x == color.x && t.color.y == color.y && t.color.z == color.z && t.color.w == color.w) {
			return i;
		}
	}
	ModelTemplate t;
	t.texture = texture;
	t.color = color;
	t.model = std::make_unique<Object3D>();
	t.model->CreateModel(ModelBuilder::ModelType::kCube, texture);
	t.model->SetEnableEnableEnvironmentMap(false);
	t.model->SetColor(color);
	templates_.push_back(std::move(t));
	return templates_.size() - 1;
}

void StageBlockRenderer::AddBlock(const std::string& texture, const Vector4& color, const Vector3& position, float scale) {
	Block block;
	block.templateIndex = FindOrCreateTemplate(texture, color);
	ModelTemplate& t = templates_[block.templateIndex];
	if (!t.pool.empty()) {
		// 前のフィールドで使っていたブロックを使い回す (GPUバッファを作らずに済む)
		block.model = std::move(t.pool.back());
		t.pool.pop_back();
	} else {
		// 同じ見た目のブロックは、頂点・テクスチャ・マテリアルを共有する
		block.model = std::make_unique<Object3D>();
		block.model->CopyModelResourceFrom(*t.model);
	}
	// 動かないので、ワールド行列 (と逆行列) はここで1回だけ計算する
	const Vector3 scale3 = { scale, scale, scale };
	const Vector3 rotate = { 0.0f, 0.0f, 0.0f };
	block.model->SetStaticWorldMatrix(MakeAffineMatrix(scale3, rotate, position));
	block.center = position;
	block.radius = kCubeHalfSize * scale * 1.7321f; // 立方体がすっぽり入る球 (半分の大きさ × √3)
	blocks_.push_back(std::move(block));
}

void StageBlockRenderer::Update(Camera* camera) {
	visibleBlocks_.clear();
	if (!camera) {
		return;
	}
	const auto planes = ExtractFrustumPlanes(camera->GetViewProjectionMatrix());
	for (Block& block : blocks_) {
		if (isCullingEnabled_ && !IsSphereVisible(planes, block.center, block.radius + cullMargin_)) {
			continue;
		}
		// 毎フレーム変わるのはカメラだけなので、カメラに関わる行列だけ更新する
		block.model->UpdateCameraOnly(camera);
		visibleBlocks_.push_back(block.model.get());
	}
}

void StageBlockRenderer::Draw() {
	for (Object3D* model : visibleBlocks_) {
		model->Draw();
	}
}

void StageBlockRenderer::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Stage Blocks")) {
		ImGui::Text("Blocks: %zu  (Visible: %zu)", blocks_.size(), visibleBlocks_.size());
		ImGui::Checkbox("Frustum Culling", &isCullingEnabled_);
		ImGui::DragFloat("Cull Margin", &cullMargin_, 0.05f, 0.0f, 10.0f);
		ImGui::TreePop();
	}
#endif
}
