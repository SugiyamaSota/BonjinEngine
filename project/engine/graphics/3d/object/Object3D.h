#pragma once
#include "BaseObject.h" 
#include "Skeleton.h"
#include <optional>

namespace Bonjin {

class Object3D : public BaseObject
{
public:
	// --- コンストラクタ・デストラクタ ---
    Object3D();
    ~Object3D() override;

	// 更新・描画処理関数
    void Update(const WorldTransform& worldTransform, Camera* camera);
    void Update(const Matrix4x4& worldMatrix, Camera* camera);
    void Draw() override;

    // --- 動かない物用 (ブロックなど) ---
    // ワールド行列を設定する。逆行列の計算もここで1回だけ行う (置いたときに1回呼ぶ)
    void SetStaticWorldMatrix(const Matrix4x4& worldMatrix);
    // カメラに関わる部分 (WVP行列・カメラ位置) だけ更新する (毎フレーム呼ぶ)
    void UpdateCameraOnly(Camera* camera);

    /// <summary>
    /// デバッグ描画処理関数
    /// </summary>
    void DrawImGui(const std::string& label) override;

    // スキニングデータへのアクセス
    std::optional<Skeleton>& GetSkeleton() { return skeleton_; }
    std::optional<SkinCluster>& GetSkinCluster() { return skinCluster_; }

private:

	// Object3D固有のリソースセットアップ関数
    void SetupResources() override;

    // --- Object3D特有のリソース ---
    // WVPリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_ = nullptr;
    TransformationMatrix* wvpData_ = nullptr;

    // カメラリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_ = nullptr;
    CameraForGPU* cameraData_ = nullptr;

    // トランスフォーム情報
    WorldTransform transform_;
    // SetStaticWorldMatrix で設定したワールド行列 (GPU用のバッファは読み出しが遅いのでCPU側にも持つ)
    Matrix4x4 staticWorldMatrix_{};
    Matrix4x4 viewMatrix_;
    Matrix4x4 projectionMatrix_;
    Matrix4x4 viewProjectionMatrix_;

    // スキニングデータ
    std::optional<Skeleton> skeleton_;
    std::optional<SkinCluster> skinCluster_;
};

} // namespace Bonjin
